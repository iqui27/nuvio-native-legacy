package space.nuvio.nativelegacy

import android.app.Activity
import android.content.Context
import android.net.Uri
import android.graphics.Bitmap
import android.graphics.Color
import android.view.PixelCopy
import android.widget.ImageView
import android.os.Handler
import android.os.HandlerThread
import android.os.Looper
import android.os.SystemClock
import android.util.Log
import android.view.Gravity
import android.view.SurfaceHolder
import android.view.SurfaceView
import android.view.View
import android.widget.FrameLayout
import androidx.media3.common.AudioAttributes
import androidx.media3.common.C
import androidx.media3.common.Format
import androidx.media3.common.MediaItem
import androidx.media3.common.MimeTypes
import androidx.media3.common.PlaybackException
import androidx.media3.common.Player
import androidx.media3.common.Timeline
import androidx.media3.common.TrackSelectionOverride
import androidx.media3.common.Tracks
import androidx.media3.common.VideoSize
import androidx.media3.common.text.CueGroup
import androidx.media3.common.util.UnstableApi
import androidx.media3.datasource.DefaultDataSource
import androidx.media3.datasource.DefaultHttpDataSource
import androidx.media3.datasource.DataSourceException
import androidx.media3.datasource.HttpDataSource
import androidx.media3.exoplayer.DecoderReuseEvaluation
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.TransferListener
import androidx.media3.exoplayer.DefaultLoadControl
import androidx.media3.exoplayer.DefaultRendererCapabilitiesList
import androidx.media3.exoplayer.ExoPlaybackException
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.exoplayer.hls.HlsManifest
import androidx.media3.exoplayer.LoadControl
import androidx.media3.exoplayer.Renderer
import androidx.media3.exoplayer.RendererCapabilities
import androidx.media3.exoplayer.analytics.AnalyticsListener
import androidx.media3.exoplayer.audio.AudioSink
import androidx.media3.exoplayer.audio.DefaultAudioSink
import androidx.media3.exoplayer.mediacodec.MediaCodecDecoderException
import androidx.media3.exoplayer.source.DefaultMediaSourceFactory
import androidx.media3.extractor.DefaultExtractorsFactory
import space.nuvio.nativelegacy.audiosync.SyncLog
import space.nuvio.nativelegacy.audiosync.selectedAudioFormat
import androidx.media3.exoplayer.source.MediaSource
import androidx.media3.exoplayer.source.MergingMediaSource
import androidx.media3.exoplayer.source.WrappingMediaSource
import androidx.media3.exoplayer.source.preload.PreloadException
import androidx.media3.exoplayer.source.preload.PreloadMediaSource
import androidx.media3.exoplayer.trackselection.DefaultTrackSelector
import androidx.media3.exoplayer.upstream.DefaultAllocator
import androidx.media3.exoplayer.upstream.DefaultBandwidthMeter
import java.io.InterruptedIOException
import java.util.concurrent.atomic.AtomicInteger

// Retomada so com percentual (centesimos de ponto) em ms, com a mesma regra do
// player.c: ate o piso o filme comeca do inicio (0), numa carga so.
internal fun pontoDaFracao(duracaoMs: Long, fracao: Int, pisoMs: Int): Long =
    (duracaoMs * fracao / 10000L).let { if (it > pisoMs) it else 0L }

// Player do Nuvio no Android TV: Media3 ExoPlayer numa SurfaceView ATRAS da
// SDLSurface (o C abre um furo transparente por onde ela aparece, ver
// src/video_android.c). Mesma ABI do host .NET do .tpk (tizen-tpk/Video.cs):
// o C pede por abrir/parar/pausar/buscar/volume/janela/escolher de QUALQUER
// fio e tudo aqui passa ao fio principal; o que acontece volta ao C pelos
// natives, sempre do fio principal.
//
// Sessao monotonica: cada abrir/parar sobe `sessao`, e todo callback confere o
// numero em que nasceu. Um player velho nao fala mais depois de liberado.
//
// Eventos (nativeEvento): 1 PRONTO(durMs) 2 TOCANDO 3 PAUSADO 4 FIM 5 ERRO(cod, C.TRACK_TYPE_* do renderer)
// 6 TAMANHO(w,h) 7 BUFFER(pct) 8 PRIMEIRO_QUADRO, e a extensao 9 = a fonte tem
// audio mas nenhuma faixa tem decoder aqui (o C responde video_audio_nao_suportado).
//
// Tipo 2 do escolher() = atraso de legenda em ms: fica GUARDADO aqui e vale
// adiando a entrega de cada cue ao C (so atraso positivo; adiantar um cue que
// ainda nao chegou nao da). O estilo inteiro e do C.
@androidx.annotation.OptIn(UnstableApi::class)
object NvPlayer {
    private const val TAG = "NvPlayer"
    private const val EV_PRONTO = 1
    private const val EV_TOCANDO = 2
    private const val EV_PAUSADO = 3
    private const val EV_FIM = 4
    private const val EV_ERRO = 5
    private const val EV_TAMANHO = 6
    private const val EV_BUFFER = 7
    private const val EV_PRIMEIRO_QUADRO = 8
    private const val EV_AUDIO_SEM_DECODER = 9
    private const val EV_SUPERFICIE_ESTAVEL = 10
    private const val EV_LIVE_RECOVERY = 11
    private const val EV_LIVE_SEGMENT = 12
    private const val EV_SEEK_DESISTIU = 13

    private const val TELA_W = 1920   // coordenadas de layout do app
    private const val TELA_H = 1080
    private const val FAIXAS_MAX = 64 // NV_FAIXA_MAX do C
    private const val TIQUE_MS = 250L
    private const val RETRY_DECODER_MS = 5000L

    private val principal = Handler(Looper.getMainLooper())
    @Volatile private var activity: Activity? = null
    // isLowRamDevice/memoryClass medidos no criarPlayer (true = pouca RAM;
    // false tambem antes de medir). CargaPlayer le sem Context.
    @Volatile internal var poucaRamAparelho = false
    private var camada: FrameLayout? = null
    private var interfaceMobile = false
    private var superficie: SurfaceView? = null
    // #202: a TCL segurou o AudioFlinger por 27-38 s ao soltar o audio do filme
    // anterior; release() no fio principal congelava o app. Cada abertura tem a
    // sua SurfaceView e o player velho e solto num fio proprio.
    private val liberacoesEmCurso = AtomicInteger()
    private var ouvinteAtual: Player.Listener? = null
    private var analiticoAtual: AnalyticsListener? = null

    // Tudo abaixo so no fio principal.
    private var player: ExoPlayer? = null
    @Volatile private var sessao = 0
    // Invalida um abrir/seek ainda na fila antes de o fio principal executa-lo.
    // A sessao acima segue protegendo os callbacks do ExoPlayer liberado.
    private val pedidos = AtomicInteger()
    private var pedidoAtivo = 0
    private var inicioAtualMs = 0
    // 2.0.3: retomada so com percentual (centesimos de ponto, 0 = nada). Fica
    // pendente ate a timeline trazer a duracao do container; aplicada antes
    // do primeiro quadro, o C nao busca depois do "pronto".
    private var fracaoAtual = 0
    private var fracaoPendente = 0
    private var geracaoNative = 0
    private var retomadaSemRangeAvisada = false
    @Volatile private var limitedNext = false
    private var limitedSession = false
    @JvmStatic fun limitedConnections(on: Int) { limitedNext = on != 0 }
    private var urlAtual = ""
    private var cabAtual = ""
    private var abriuEm = 0L
    private var retentou = false
    private var preferirFfmpegAudio = false
    private var recuperacaoLive: LiveWindowRecovery? = null
    private var pronto = false
    private var duracaoEnviada = -1
    private var videoW = 0
    private var videoH = 0
    private var temJanela = false
    private var jx = 0
    private var jy = 0
    private var jw = TELA_W
    private var jh = TELA_H
    private var atrasoMs = 0
    private var audios = ArrayList<Pair<Tracks.Group, Int>>()
    private var legendas = ArrayList<Pair<Tracks.Group, Int>>()
    private var assinatura = ""
    private var decoderDv = false
    private var ultHdr = ""
    private var ultDv = -1
    private var ultAtmos = -1
    private var avisouSemAudio = false
    private var quadrosPerdidos = 0L
    // On-device thumbnails (MiniaturaMotor): dropped frames of the open playback, for the per-title summary.
    @JvmStatic fun quadrosPerdidosAgora(): Long = quadrosPerdidos
    @Volatile private var audioFalhas = 0L
    @JvmStatic fun audioFalhasAgora(): Long = audioFalhas
    @JvmStatic fun contexto(): android.content.Context? = activity?.applicationContext

    private var statsTiques = 0
    private var bufferAlvoMs = androidx.media3.exoplayer.DefaultLoadControl.DEFAULT_MAX_BUFFER_MS
    private var bufferMinMs = 0
    private var bufferBytes = 0

    // --- natives (src/video_android.c, Java_space_nuvio_nativelegacy_NvPlayer_*) ---
    @JvmStatic external fun nativeIniciar()
    @JvmStatic external fun nativeLimitedStatus(): Int
    @JvmStatic external fun nativeRedeFraca(url: String): Boolean
    @JvmStatic external fun nativeTunneling(): Boolean
    @JvmStatic external fun nativeAudioAtrasoMs(): Int

    @JvmStatic external fun nativeAudioSaidaReset(geracao: Int)
    @JvmStatic external fun nativeAudioSaidaRota(tipo: Int)
    @JvmStatic external fun nativeAudioSaidas(tipos: IntArray, nomes: Array<String>, rota: Int)
    @JvmStatic external fun nativeAudioSaidaModo(geracao: Int, pcmSaida: Boolean, offload: Boolean, tunneling: Boolean)
    @JvmStatic external fun nativeStereoDownmix(): Boolean
    @JvmStatic external fun nativeHdr10pStrip(): Boolean
    @JvmStatic external fun nativeBarrasPretas(): Boolean
    @JvmStatic external fun nativeAfr(): Int
    @JvmStatic external fun nativeEvento(tipo: Int, a: Int, b: Int)
    @JvmStatic external fun nativeErro(geracao: Int, cod: Int, tipo: Int)
    // flags (#287): 1 = forcada (SELECTION_FLAG_FORCED), 2 = SDH
    // (ROLE_FLAG_DESCRIBES_MUSIC_AND_SOUND); nome = Format.label.
    // mime/canais (#293): codec e canais da faixa de audio; mime tambem
    // identifica ASS na legenda. trilhaMkv = Format.id/TrackNumber do Matroska.
    @JvmStatic external fun nativeFaixa(tipo: Int, idx: Int, lingua: String, flags: Int, nome: String, mime: String, canais: Int, trilhaMkv: Int)
    @JvmStatic external fun nativeFaixasFim(selAudio: Int, selLeg: Int)
    @JvmStatic external fun nativeDoador(geracao: Int, evento: Int, a: Int, texto: String)
    // The matcher of the LG and Samsung players (src/dts/dts_match.inc), for CasadorAudio.
    @JvmStatic external fun nativeCasarAbrir(lado: Int, taxa: Int, max: Int): Int
    @JvmStatic external fun nativeCasarMono(lado: Int, mono: FloatArray, n: Int)
    @JvmStatic external fun nativeCasar(inicio: Double, inicioDoador: Double, centro: Double, raio: Double): String
    @JvmStatic external fun nativeLegenda(texto: String, durMs: Int)
    @JvmStatic external fun nativeLive(): Boolean
    @JvmStatic external fun nativeLiveRequest(geracao: Int)
    @JvmStatic external fun nativePos(ms: Long, bufferFimMs: Long, live: Boolean,
                                      sampleBytes: Int, geracao: Int)
    @JvmStatic external fun nativeDecoder4k(hevc: Int, avc: Int, vp9: Int, av1: Int)
    @JvmStatic external fun nativeTela(hdr: Int, dv: Int)
    @JvmStatic external fun nativeAudioCap(truehd: Int, dts: Int, dtshd: Int, eac3: Int, ac3: Int)
    @JvmStatic external fun nativeHdr(hdr: String, dv: Int, atmos: Int)
    @JvmStatic external fun nativeInfo(codec: String, container: String, fps: Float, kbps: Int)
    @JvmStatic external fun nativeErroTexto(texto: String)
    @JvmStatic external fun nativeAudioLog(texto: String)
    @JvmStatic external fun nativeRetomada(geracao: Int, aceita: Int)
    // Piso da retomada em ms (PLAYER_RETOMAR_MIN_SEG, player.h): o numero mora so no C.
    @JvmStatic external fun nativeRetomarMinMs(): Int
    @JvmStatic external fun nativeFitPassiva(rede: Long, geracao: Int, origem: String, kbps: IntArray, fimMs: Long)
    @JvmStatic external fun nativePreparoRede(permite: Boolean)
    @JvmStatic external fun nativePartidaPermitida(geracao: Int): Boolean
    @JvmStatic external fun nativePartidaKbps(rede: Long, origem: String): Int
    @JvmStatic external fun nativeAudioPcm(pcm: ShortArray, n: Int, ptsUs: Long)
    @JvmStatic external fun nativeAudioEstado(fmt: Int)
    @JvmStatic external fun nativeAudioSyncDisponivel(): Boolean
    @JvmStatic external fun nativeAudioSyncModelo(chave: String, de: LongArray, escala: DoubleArray,
                                                  desloc: DoubleArray, estimado: Boolean)
    @JvmStatic external fun nativeAudioSyncFalhou(chave: String, motivo: String)
    @JvmStatic external fun nativeAudioSyncTrocar(chave: String, url: String)
    @JvmStatic external fun nativeAudioSyncCandidatas(): String?
    @JvmStatic external fun nativeAudioSyncFalas(url: String): String?
    // Estatisticas ao vivo (src/estatvivo.h), 1x/s pelo tique: bytes do socket
    // (-1 = esta abertura nao passou pelo ParaleloDataSource, ex. HLS), buffer
    // a frente e o alvo do DefaultLoadControl em ms, downloads ativos e pool, 1o byte,
    // quadros perdidos (onDroppedVideoFrames) e entregues; host final.
    @JvmStatic external fun nativeStats(bytes: Long, bufferMs: Int, alvoMs: Int, conexoes: Int, poolConexoes: Int,
                                        primeiroByteMs: Int, perdidos: Long, quadros: Long, host: String,
                                        minMs: Int, alvoMb: Int, carregando: Int)

    // F06 sincronia por audio (AudioSyncTap.kt / SaidaAudioSink.kt). Fio de
    // reproducao; o C so copia para um anel limitado (src/audsync.c).
    private var tap = AudioSyncTap(
        { pcm, n, pts -> try { nativeAudioPcm(pcm, n, pts) } catch (t: UnsatisfiedLinkError) { } },
        { fmt -> try { nativeAudioEstado(fmt) } catch (t: UnsatisfiedLinkError) { } }
    )
    private var recursosAtuais: RecursosPlayer? = null

    // F07 (src/video_android.c -> cacheboost.h): seek cache state of this open.
    // The audio output state for the boost is F06's nativeAudioEstado (one
    // detection for both: PCM vs bitstream at the sink input).
    @JvmStatic external fun nativeCache(estado: Int, pedidoMb: Int, limiteMb: Int, usadoMb: Int)

    // --- F07: seek cache and volume boost ---------------------------------------
    // The cache limit is STICKY (the C side sends it only when it changes) and
    // read at each open; any thread writes it, the open reads it on main.
    @Volatile private var cacheMbPedido = 0
    // Warm resume (#492): id of the title of the NEXT open ("" = trailer or
    // channel: it neither keeps nor drops the kept cache) and of the cache
    // being kept when this one closes.
    @Volatile private var tituloPedido = ""
    private var tituloAberto = ""
    private var chaveAberta = ""
    @Volatile private var mornoLigado = true
    private var quadroBitmap: Bitmap? = null
    private var quadroTitulo = ""
    private var quadroUrl = ""
    private var quadroCabecalhos = ""
    private var quadroAte = 0L
    private var quadroPedido = 0
    private var quadroView: ImageView? = null
    @Volatile private var quadroVisivel = false
    private var capturando = false
    @JvmStatic fun morno(ligado: Int) {
        mornoLigado = ligado != 0
        if (!mornoLigado) principal.post { esquecerQuadro(); CacheMidia.descartar("warm resume off") }
    }
    private fun esconderQuadro() {
        quadroVisivel = false
        quadroView?.let { (it.parent as? FrameLayout)?.removeView(it) }
        quadroView = null
    }
    private fun esquecerQuadro() {
        quadroPedido++; esconderQuadro()
        quadroBitmap?.recycle(); quadroBitmap = null
        quadroTitulo = ""; quadroUrl = ""; quadroCabecalhos = ""
    }
    // PixelCopy reads the hardware Surface, not SDL's transparent framebuffer.
    // Never wait for it on exit. One small bitmap and one request, no decoder held.
    @JvmStatic fun quadro(acao: Int): Int {
        if (acao == 3) return if (quadroVisivel) 1 else 0
        principal.post {
            if (acao == 0) { esquecerQuadro(); return@post }
            if (acao == 2) {
                // A ilha ainda não resolveu a nova fonte. Aguarde a abertura
                // para mostrar uma imagem que depende de cabeçalhos.
                if (quadroCabecalhos.isEmpty()) mostrarQuadro(quadroUrl, quadroTitulo, "")
                return@post
            }
            if (acao != 1 || !mornoLigado || capturando || tituloAberto.isEmpty() || !quadroVisto) return@post
            val sv = superficie ?: return@post
            if (!sv.holder.surface.isValid) return@post
            val titulo = tituloAberto; val url = urlAtual; val cab = cabAtual; val token = ++quadroPedido
            val b = try { Bitmap.createBitmap(480, (480 * videoH / videoW.coerceAtLeast(1)).coerceIn(1, 480), Bitmap.Config.ARGB_8888) }
                    catch (_: OutOfMemoryError) { return@post }
            capturando = true
            try {
                PixelCopy.request(sv, b, { resultado ->
                    capturando = false
                    if (resultado == PixelCopy.SUCCESS && token == quadroPedido && mornoLigado) {
                        quadroBitmap?.recycle(); quadroBitmap = b; quadroTitulo = titulo; quadroUrl = url
                        quadroCabecalhos = cab
                        quadroAte = SystemClock.elapsedRealtime() + CacheSessao.LIMITE_MS
                    } else b.recycle()
                }, principal)
            } catch (_: Exception) { capturando = false; b.recycle() }
        }
        return 0
    }
    // ON-DEVICE THUMBNAILS (MiniaturaMotor / miniatura_android.c): the frame ON SCREEN as a 32x18 grey signature
    // plus the position it was taken at, for the check that a smaller copy lines up with what plays. A 160x90
    // PixelCopy of the same Surface as quadro(): no download, no decoder, nothing the player feels. Called from a
    // worker thread (never the main one); null while not playing or when the copy fails.
    @JvmStatic fun assinaturaTela(): ByteArray? {
        if (Looper.myLooper() == Looper.getMainLooper()) return null
        val pronto = java.util.concurrent.CountDownLatch(1)
        var saida: ByteArray? = null
        principal.post {
            val sv = superficie; val p = player
            if (sv == null || p == null || !sv.holder.surface.isValid || !p.isPlaying || videoW <= 0 || videoH <= 0) {
                pronto.countDown(); return@post
            }
            val b = try { Bitmap.createBitmap(160, (160 * videoH / videoW).coerceIn(16, 160), Bitmap.Config.ARGB_8888) }
                    catch (_: OutOfMemoryError) { pronto.countDown(); return@post }
            val pos = p.currentPosition
            try {
                PixelCopy.request(sv, b, { r ->
                    if (r == PixelCopy.SUCCESS) saida = MiniaturaMotor.assinaturaDe(b, pos)
                    b.recycle(); pronto.countDown()
                }, principal)
            } catch (_: Exception) { b.recycle(); pronto.countDown() }
        }
        pronto.await(800, java.util.concurrent.TimeUnit.MILLISECONDS)
        return saida
    }
    private fun mostrarQuadro(url: String, titulo: String, cabecalhos: String) {
        esconderQuadro()
        if (titulo.isEmpty()) return // Home trailer leaves the last title snapshot alone.
        if (!mornoLigado || SystemClock.elapsedRealtime() >= quadroAte || titulo != quadroTitulo ||
            url != quadroUrl || cabecalhos != quadroCabecalhos) { esquecerQuadro(); return }
        val b = quadroBitmap ?: return
        val act = activity ?: return; val c = camada ?: return
        val v = ImageView(act)
        v.setBackgroundColor(android.graphics.Color.BLACK)
        v.scaleType = ImageView.ScaleType.FIT_CENTER
        v.setImageBitmap(b); v.isFocusable = false
        c.addView(v, FrameLayout.LayoutParams(FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT))
        quadroView = v; quadroVisivel = true
    }
    private var cacheMidia: CacheMidia? = null
    private var cacheEstado = CacheSessao.DESLIGADO
    private var cacheTiques = 0
    // Volume of this open (0..200) and the processor of its audio sink.
    private var ganhoPct = 100
    // With bitstream (passthrough) the processor is bypassed by the sink, so
    // its gain needs no passthrough state here; C caps the row at 100%.
    private var processador: GanhoAudioProcessor? = null
    @Volatile private var normalizarVolume = false
    @JvmStatic fun normalizar(ligado: Int) {
        normalizarVolume = ligado != 0
        principal.post { processador?.normalizar = normalizarVolume }
    }
    private const val CACHE_RELATO_TIQUES = 8      // 8 x 250 ms: usage every 2 s

    private fun relatarCache(minha: Int) {
        if (!atual(minha)) return
        val c = cacheMidia
        val ativo = c != null && cacheEstado == CacheSessao.ATIVO
        try {
            nativeCache(cacheEstado, cacheMbPedido, if (ativo) c!!.limiteMb else 0, if (ativo) c!!.usadoMb() else 0)
        } catch (e: UnsatisfiedLinkError) { Log.w(TAG, "cache sem lib: $e") }
    }

    private var volumePct = 100
    private fun relatarPreviewAudio() {
        val p = player ?: return
        if (!temJanela) return
        var count = 0
        var selected = -1
        for (g in p.currentTracks.groups) if (g.type == C.TRACK_TYPE_AUDIO) {
            for (i in 0 until g.length) {
                if (g.isTrackSelected(i)) selected = count
                count++
            }
        }
        relatarAudio(sessao, "preview muted=${volumePct == 0} volume=${p.volume} audioTracks=$count selected=$selected")
    }

    private fun aplicarGanho() {
        player?.volume = volumePct / 100f * GanhoMath.volumePlayer(ganhoPct)
        processador?.ganho = GanhoMath.reforco(ganhoPct)
    }

    // StreamFit passivo (PassivoMedidor.kt). Entrega de qualquer fio (os
    // pedacos baixam em fios proprios); o C so trava um mutex curto.
    private val medidor = PassivoMedidor(
        { SystemClock.elapsedRealtime() }, { System.currentTimeMillis() }, { PassivoMedidor.redeGlobal }
    ) { e ->
        try { nativeFitPassiva(e.rede, e.geracao, e.origem, e.kbps, e.fimMs) }
        catch (t: UnsatisfiedLinkError) { Log.w(TAG, "passivo sem lib: $t") }
    }
    @Volatile private var medidorToken = 0L
    private fun medirEstado(p: ExoPlayer) {
        val st = p.playbackState
        medidor.estado(medidorToken,
            p.playWhenReady && (st == Player.STATE_READY || st == Player.STATE_BUFFERING), pronto)
    }

    private fun atual(minha: Int) = minha == sessao && pedidoAtivo == pedidos.get()
    private fun confirmarRetomada(geracao: Int, aceita: Boolean) {
        if (geracao != 0) try { nativeRetomada(geracao, if (aceita) 1 else 0) }
        catch (e: UnsatisfiedLinkError) { Log.w(TAG, "retomada sem lib: $e") }
    }

    // O ponto exato vai na abertura antes de o servidor revelar que ignora
    // Range. Quando a timeline mostra que essa sessao nao pode buscar, corrige
    // o ack antes do EV_PRONTO: o C tenta o seek de retomada, recebe a recusa
    // e protege o progresso antigo em vez de grava-la sobre o zero.
    private fun avisarRetomadaSemRange(p: ExoPlayer, minha: Int) {
        if (pronto || retomadaSemRangeAvisada || !atual(minha)) return
        if (inicioAtualMs <= 0 && fracaoAtual <= 0) return
        if (recursosAtuais?.semRange?.visto != true || p.isCurrentMediaItemSeekable) return
        retomadaSemRangeAvisada = true
        Log.w(TAG, "[player] retomada sem Range: sessao nao buscavel; ponto salvo protegido")
        confirmarRetomada(geracaoNative, false)
        ev(EV_SEEK_DESISTIU, geracaoNative, inicioAtualMs / 1000)
    }

    // #345: uploaded app logs do not include Kotlin's logcat diagnostics.
    private fun relatarAudio(minha: Int, texto: String) {
        if (!atual(minha)) return
        val linha = "sessao=$minha $texto"
        Log.i(TAG, "[audio] $linha")
        try { nativeAudioLog(linha) } catch (_: UnsatisfiedLinkError) { }
    }

    // Exception messages may include stream Format.id/label or URLs (#345).
    private fun camposErroAudio(erro: Throwable): String {
        val formato = when (erro) {
            is AudioSink.InitializationException -> erro.format
            is AudioSink.WriteException -> erro.format
            is AudioSink.ConfigurationException -> erro.format
            else -> null
        }
        val codigo = when (erro) {
            is AudioSink.WriteException -> erro.errorCode
            is MediaCodecDecoderException -> erro.errorCode
            is android.media.MediaCodec.CodecException -> erro.errorCode
            else -> null
        }
        val recuperavel = when (erro) {
            is AudioSink.InitializationException -> erro.isRecoverable
            is AudioSink.WriteException -> erro.isRecoverable
            is android.media.MediaCodec.CodecException -> erro.isRecoverable
            else -> null
        }
        return "erro=${erro.javaClass.simpleName}" +
            (if (erro is AudioSink.UnexpectedDiscontinuityException)
                " expectedUs=${erro.expectedPresentationTimeUs} actualUs=${erro.actualPresentationTimeUs}" else "") +
            (codigo?.let { " errorCode=$it" } ?: "") +
            (formato?.let { " hz=${it.sampleRate} canais=${it.channelCount} encoding=${it.pcmEncoding} mime=${it.sampleMimeType}" } ?: "") +
            (recuperavel?.let { " isRecoverable=$it" } ?: "")
    }

    // Fatal cause chains retain only class names and allowlisted numeric fields.
    private fun camposErroCausa(erro: Throwable): String {
        return erro.javaClass.simpleName + when (erro) {
            is ExoPlaybackException -> " errorCode=${erro.errorCode} type=${erro.type} rendererIndex=${erro.rendererIndex}"
            is PlaybackException -> " errorCode=${erro.errorCode}"
            is HttpDataSource.InvalidResponseCodeException -> " responseCode=${erro.responseCode} errorCode=${erro.reason}"
            is DataSourceException -> " errorCode=${erro.reason}"
            is AudioSink.WriteException -> " errorCode=${erro.errorCode}"
            is MediaCodecDecoderException -> " errorCode=${erro.errorCode}"
            is android.media.MediaCodec.CodecException -> " errorCode=${erro.errorCode}"
            else -> ""
        }
    }

    private fun ev(tipo: Int, a: Int = 0, b: Int = 0) {
        try { nativeEvento(tipo, a, b) } catch (e: UnsatisfiedLinkError) { Log.w(TAG, "evento $tipo sem lib: $e") }
    }
    private fun evErro(geracao: Int, cod: Int, tipo: Int) {
        ultimoDestino.esquecer()
        if (geracao > 0) {
            try {
                nativeErro(geracao, cod, tipo)
                return
            } catch (e: UnsatisfiedLinkError) {
                Log.w(TAG, "nativeErro sem lib ($geracao): $e")
            }
        }
        ev(EV_ERRO, cod, tipo)
    }

    // One silent, surface-free player. Its request counter is independent of
    // the visible session: even a queued prepare is invalidated by Back/stop.
    private data class ConsultaPreparo(val token: Int, val estado: Int)
    private val travaPreparo = Any()
    private val pedidosPreparo = AtomicInteger()
    @Volatile private var consultaPreparo = ConsultaPreparo(0, 0)
    @Volatile private var preparo: Preparo? = null
    @Volatile private var redeLivre = 0L
    private val ultimoDestino = UltimoDestino()
    private const val PREPARO_MAX_US = 5_000_000L
    private const val PREPARO_ESPERA_MS = 30_000L

    // Fio da conectividade. O cancelamento só alcança recursos especulativos,
    // nunca o vídeo que a pessoa já pediu para ver.
    internal fun redeParaPreparo(rede: Long) {
        synchronized(travaPreparo) {
            if (rede == redeLivre) return
            val anterior = redeLivre
            redeLivre = rede
            if (anterior != 0L) {
                if (consultaPreparo.token != 0) Log.i(TAG, "[preparo] cancelado motivo=rede")
                cancelarPreparo(0)
            }
            try { nativePreparoRede(rede > 0L) } catch (_: UnsatisfiedLinkError) { redeLivre = 0L }
        }
    }

    private class CargaPlayer(val minMs: Int, maxMs: Int, val bytes: Int, preparando: Boolean) :
        DefaultLoadControl(DefaultAllocator(true, C.DEFAULT_BUFFER_SEGMENT_SIZE),
            minMs, maxMs, 2_500, 5_000, bytes, false, 0, false) {
        @Volatile var adotada = !preparando
        @Volatile var cancelada = false
        // Prototipo da qualidade adaptavel (src/qualadapt.h): so o C compilado
        // com ele chama segurarCarga. Abaixo de 3 s a carga volta sozinha.
        @Volatile var segurada = false
        var redeDoPreparo = 0L
        var partida: PartidaPlayer? = null
        fun validarRede() {
            if (cancelada) throw InterruptedIOException("preparation canceled")
            if (!adotada && (redeDoPreparo == 0L || redeDoPreparo != redeLivre))
                throw InterruptedIOException("preparation network changed")
        }
        // At most 1/16 of the heap (1/32 on low-RAM, where the active player
        // and the parallel downloader already press the limit), with the same
        // heap ceiling as normal play.
        private val tetoPreparo = (Runtime.getRuntime().maxMemory() / (if (poucaRamAparelho) 32 else 16))
            .coerceIn(8L shl 20, (if (poucaRamAparelho) 8L else 16L) shl 20).coerceAtMost(bytes.toLong()).toInt()
        fun esperarCapacidade() {
            // HLS/DASH can load a whole large segment between LoadControl
            // checks. Pause reads at the same allocator ceiling as progressive
            // media, retaining the paused player instead of letting that chunk
            // overrun the preparation budget. Loader cancellation interrupts it.
            while (!adotada && !cancelada && allocator.totalBytesAllocated >= tetoPreparo) {
                validarRede()
                try { Thread.sleep(20) }
                catch (_: InterruptedException) {
                    Thread.currentThread().interrupt()
                    throw InterruptedIOException("preparation canceled")
                }
            }
            validarRede()
        }
        fun cheio() = allocator.totalBytesAllocated >= tetoPreparo
        override fun shouldContinueLoading(parameters: LoadControl.Parameters): Boolean =
            if (adotada) !(segurada && parameters.bufferedDurationUs > 3_000_000L) && super.shouldContinueLoading(parameters)
            else parameters.bufferedDurationUs < PREPARO_MAX_US && allocator.totalBytesAllocated < tetoPreparo
        override fun shouldStartPlayback(parameters: LoadControl.Parameters): Boolean {
            if (!adotada) return parameters.bufferedDurationUs >= 2_500_000L || cheio()
            if (super.shouldStartPlayback(parameters)) {
                partida?.encerrar()
                return true
            }
            val inicio = partida ?: return false
            val antecipar = inicio.antecipar(redeLivre, SystemClock.elapsedRealtime(), thumbnailIncidentAtMs,
                parameters.bufferedDurationUs, parameters.playWhenReady,
                parameters.rebuffering || parameters.lastRebufferRealtimeMs != C.TIME_UNSET,
                parameters.targetLiveOffsetUs != C.TIME_UNSET, parameters.playbackSpeed)
            if (antecipar) Log.i(TAG, "[player] partida=antecipada buffer_ms=${parameters.bufferedDurationUs / 1000}")
            return antecipar
        }
    }

    // Adoption keeps the samples already buffered. The progressive loader
    // continues at the exact unread byte through the parallel/cache chain.
    // Starting with ParaleloDataSource would allocate its 4 MB prefetch chunks
    // outside LoadControl's allocator, defeating the preparation memory cap.
    private class OrigemPlayer(@Volatile var fabrica: DataSource.Factory, private val carga: CargaPlayer,
                                private val progressivo: Boolean) : DataSource.Factory {
        // As duas decisões precedem a escrita volátil de fabrica em promover().
        // O leitor só as consulta depois de observar essa troca de fábrica.
        var primeiraLeituraFicha = false
        var continuarFicha = false
        var fichaDoInicio = false

        // O reconhecimento de MKV pede quatro bytes. O restante do cabeçalho
        // pode já ter vindo na mesma resposta, antes do salto para o índice.
        private class InicioMkv(val dados: ByteArray, val fim: Int, var destino: DataSource.Factory) {
            fun ebml() = dados[0] == 0x1a.toByte() && dados[1] == 0x45.toByte() &&
                dados[2] == 0xdf.toByte() && dados[3] == 0xa3.toByte()
        }

        override fun createDataSource(): DataSource = object : DataSource {
            private var atual: DataSource? = null
            private var fabricaAberta: DataSource.Factory? = null
            private var spec: DataSpec? = null
            private var lidos = 0L
            private var disponivel = 0L
            private var ateFim = false
            private var inicioMkv: InicioMkv? = null
            private val ouvintes = ArrayList<TransferListener>()
            override fun open(dataSpec: DataSpec): Long {
                inicioMkv = null
                spec = dataSpec; lidos = 0L; ateFim = false
                return abrirFonte(dataSpec, fabrica).also { disponivel = it }
            }
            private fun abrirFonte(dataSpec: DataSpec, fonte: DataSource.Factory): Long {
                carga.validarRede()
                val d = fonte.createDataSource()
                for (o in ouvintes) d.addTransferListener(o)
                atual = d
                fabricaAberta = fonte
                return d.open(dataSpec)
            }
            // O OK pode chegar depois do GET e antes da primeira leitura.
            // Entregue essa leitura sem repetir a faixa. Só termine na origem
            // serial se a resposta inteira couber no pedido do próprio leitor.
            private fun aproveitar(s: DataSpec, fonte: DataSource.Factory, length: Int): Boolean {
                val rede = carga.redeDoPreparo
                if (!primeiraLeituraFicha || !progressivo || fabricaAberta !is HttpPreparo ||
                    fonte !is ParaleloDataSource.Factory || rede <= 0L || rede != redeLivre ||
                    s.httpMethod != DataSpec.HTTP_METHOD_GET ||
                    s.customData != null || s.httpBody != null) return false
                val soTamanho = lidos < disponivel && HttpPreparo.fimMkv(s, disponivel)
                if (!soTamanho && (lidos != 0L || s.httpRequestHeaders.isNotEmpty())) return false
                val resposta = atual as? HttpPreparo.Resposta ?: return false
                // A continuação usará o destino resolvido. Não associe o
                // tamanho da URL de entrada a outra URL na troca de leitor.
                if ((soTamanho || disponivel > length) && atual?.uri.toString() != s.uri.toString()) return false
                val total = resposta.totalConfirmado(s, disponivel)
                if (!fonte.confirmarPreparo(s.uri, total) { rede == redeLivre }) return false
                // O salto para o índice pode coincidir com o Play. A faixa
                // validada já informa o EOF. Reabrir no byte lógico pendente,
                // sem esperar pelo corpo desta resposta ou fazer sondas extras.
                if (soTamanho) return false
                ateFim = disponivel <= length
                return true
            }
            // Entre o último byte do init e a consulta de EOF, reabrir na
            // posição seguinte pede uma faixa fora do recurso. Deixe o HTTP
            // original confirmar o EOF, sem aceitar uma resposta 206 parcial.
            private fun fimDoInit(s: DataSpec, fonte: DataSource.Factory): Boolean {
                if (progressivo || disponivel <= 0L || lidos != disponivel ||
                    fabricaAberta !is HttpPreparo || fonte !is ParaleloDataSource.Factory ||
                    s.httpMethod != DataSpec.HTTP_METHOD_GET || s.httpBody != null || s.customData != null ||
                    s.uri.path?.endsWith(".mp4", true) != true || atual?.uri.toString() != s.uri.toString()) return false
                val resposta = atual as? HttpPreparo.Resposta ?: return false
                return resposta.totalConfirmado(s, disponivel, fimAdaptativo = true) == s.position + disponivel &&
                    carga.redeDoPreparo > 0L && carga.redeDoPreparo == redeLivre
            }
            private fun lerInicioMkv(buffer: ByteArray, offset: Int, destino: DataSource.Factory): Int? {
                // Uma só chamada ao HTTP. Não aguardar o preenchimento dos 4 KiB.
                // O TransferListener já contou esses bytes. O contador lidos só
                // avança com o que o extrator recebeu, inclusive em resposta curta.
                val dados = ByteArray(4096)
                val n = atual?.read(dados, 0, dados.size) ?: C.RESULT_END_OF_INPUT
                carga.validarRede()
                // O Play pode ter chegado durante uma leitura da ficha.
                // Nunca entregar bytes da rede antiga após a troca.
                if (carga.redeDoPreparo != redeLivre) {
                    if (fabrica === fabricaAberta) throw InterruptedIOException("preparation network changed")
                    return null
                }
                if (destino !is HttpPreparo && fabrica !== destino) return null
                if (n <= 0) throw java.io.EOFException("resposta de preparo incompleta")
                val entregar = minOf(n, 4)
                dados.copyInto(buffer, offset, 0, entregar)
                lidos = entregar.toLong()
                if (n > 4) {
                    val inicio = InicioMkv(dados, n, destino)
                    // A própria origem deve servir tudo que leu. Só EBML
                    // permite passar a sobra para uma fábrica diferente.
                    if (destino is HttpPreparo || inicio.ebml()) inicioMkv = inicio
                }
                return entregar
            }
            override fun read(buffer: ByteArray, offset: Int, length: Int): Int {
                carga.esperarCapacidade()
                if (length == 0) return 0
                val s = spec
                // No pedido progressivo padrão, aproveitar somente um read
                // que a ficha já faria. Esperar pelo primeiro byte serial
                // depois do OK pode atrasar uma fonte com cabeçalho rápido.
                val anterior = fabricaAberta
                if (fichaDoInicio && progressivo && lidos == 0L && s != null && anterior is HttpPreparo &&
                    s.httpRequestHeaders.isNotEmpty() && fabrica === anterior &&
                    carga.redeDoPreparo > 0L && carga.redeDoPreparo == redeLivre &&
                    HttpPreparo.pedidoMkv(s, disponivel, length) && atual?.uri.toString() == s.uri.toString() &&
                    (atual as? HttpPreparo.Resposta)?.totalConfirmado(s, disponivel) == disponivel &&
                    fabrica === anterior) {
                    lerInicioMkv(buffer, offset, anterior)?.let { return it }
                }
                val fonte = fabrica
                val inicio = inicioMkv
                if (inicio != null) {
                    if (inicio.destino is HttpPreparo && fonte is ParaleloDataSource.Factory &&
                        primeiraLeituraFicha && inicio.ebml() && s != null &&
                        fonte.confirmarPreparo(s.uri, disponivel) { carga.redeDoPreparo == redeLivre }) {
                        inicio.destino = fonte
                    }
                    if (fonte === inicio.destino && carga.redeDoPreparo == redeLivre) {
                        val de = lidos.toInt()
                        val n = minOf(length, inicio.fim - de)
                        inicio.dados.copyInto(buffer, offset, de, de + n)
                        lidos += n
                        if (lidos == inicio.fim.toLong()) inicioMkv = null
                        return n
                    }
                    inicioMkv = null
                }
                val trocar = !ateFim && s != null && (fonte !== fabricaAberta || inicio != null) &&
                    ParaleloDataSource.serve(s.uri) &&
                    (if (s.length == C.LENGTH_UNSET.toLong()) !fimDoInit(s, fonte) else lidos < s.length)
                var aproveitado = trocar && aproveitar(s, fonte, length)
                if (aproveitado && s != null && HttpPreparo.pedidoMkv(s, disponivel, length)) {
                    lerInicioMkv(buffer, offset, fonte)?.let { return it }
                    aproveitado = false
                }
                if (trocar && !aproveitado) {
                    // AIO/debrid resolution already happened during preparation.
                    // Continue at the redirected media URL, with the same headers.
                    val destino = fabrica
                    // Com o destino guardado, o link original vai direto a ele e
                    // ainda pode voltar ao addon se o CDN recusar.
                    val finalUri = if (destino is ParaleloDataSource.Factory && destino.conheceDestino(s.uri)) s.uri
                        else atual?.uri ?: s.uri
                    val antecipar = continuarFicha && progressivo && destino is ParaleloDataSource.Factory &&
                        carga.redeDoPreparo == redeLivre
                    val restante = ParaleloDataSource.continuarPreparo(s, finalUri, lidos, antecipar)
                    atual?.close()
                    abrirFonte(restante, destino)
                }
                val n = atual?.read(buffer, offset, length) ?: C.RESULT_END_OF_INPUT
                if (n == C.RESULT_END_OF_INPUT && (ateFim || aproveitado) && lidos < disponivel)
                    throw java.io.EOFException("resposta de preparo incompleta")
                if (n > 0) lidos += n
                return n
            }
            override fun getUri(): Uri? = atual?.uri
            override fun getResponseHeaders(): Map<String, List<String>> = atual?.responseHeaders ?: emptyMap()
            override fun close() {
                inicioMkv = null
                try { atual?.close() } finally { atual = null; spec = null; fabricaAberta = null }
            }
            override fun addTransferListener(transferListener: TransferListener) {
                ouvintes.add(transferListener)
                atual?.addTransferListener(transferListener)
            }
        }
    }

    private class SeletorAudioPreparo(context: Context, private val preferencia: String, escolha: EscolhaAudio) :
        SeletorPar(context, escolha) {

        private data class FaixaAudio(
            val renderer: Int,
            val grupo: androidx.media3.common.TrackGroup,
            val indice: Int,
            val idioma: String,
            val selecionada: Boolean
        )

        override fun selectAllTracks(
            mappedTrackInfo: androidx.media3.exoplayer.trackselection.MappingTrackSelector.MappedTrackInfo,
            rendererFormatSupports: Array<Array<IntArray>>,
            rendererMixedMimeTypeAdaptationSupports: IntArray,
            params: DefaultTrackSelector.Parameters
        ): Array<androidx.media3.exoplayer.trackselection.ExoTrackSelection.Definition?> {
            val definicoes = super.selectAllTracks(mappedTrackInfo, rendererFormatSupports,
                rendererMixedMimeTypeAdaptationSupports, params)
            if (preferencia.isEmpty()) return definicoes

            // TrackSelectionUtil.buildTracks and publicarFaixas use this exact
            // renderer/group/track order. C receives only FORMAT_HANDLED audio,
            // capped at FAIXAS_MAX, not every format the selector can try playing.
            val faixas = ArrayList<FaixaAudio>(FAIXAS_MAX)
            publicar@ for (r in 0 until mappedTrackInfo.rendererCount) {
                if (mappedTrackInfo.getRendererType(r) != C.TRACK_TYPE_AUDIO) continue
                val grupos = mappedTrackInfo.getTrackGroups(r)
                for (g in 0 until grupos.length) {
                    val grupo = grupos[g]
                    if (grupo.type != C.TRACK_TYPE_AUDIO) continue
                    for (i in 0 until grupo.length) {
                        if (mappedTrackInfo.getTrackSupport(r, g, i) != C.FORMAT_HANDLED) continue
                        if (ordinalDoador(grupo.getFormat(i)) != null) continue
                        val selecao = definicoes[r]
                        faixas.add(FaixaAudio(r, grupo, i, codigoPublicado(grupo.getFormat(i).language),
                            selecao != null && selecao.group == grupo && i in selecao.tracks))
                        if (faixas.size == FAIXAS_MAX) break@publicar
                    }
                }
            }
            if (faixas.size < 2) return definicoes

            // Tracks marks every member of an adaptive definition selected. C
            // keeps the FIRST such published member, or audioAtual=0 if none was
            // published as selected. Preserve the full definition in either case.
            val atual = faixas.firstOrNull { it.selecionada } ?: faixas[0]
            if (atual.idioma.isNotEmpty() && casa(atual.idioma, preferencia)) return definicoes
            val alvo = faixas.firstOrNull { it.idioma.isNotEmpty() && casa(it.idioma, preferencia) }
                ?: return definicoes

            for (r in definicoes.indices) {
                if (mappedTrackInfo.getRendererType(r) == C.TRACK_TYPE_AUDIO) definicoes[r] = null
            }
            definicoes[alvo.renderer] = androidx.media3.exoplayer.trackselection.ExoTrackSelection.Definition(
                alvo.grupo, alvo.indice)
            return definicoes
        }

        // The native path first copies Format.language through deJString's 16-byte
        // buffer, rejects ONLY these exact lower-case sentinels, then snprintf
        // copies at most seven UTF-8 bytes into VideoFaixa.idioma[8]. Latin-1 here
        // is a lossless byte key: truncation may end inside a UTF-8 character.
        private fun codigoPublicado(raw: String?): String {
            if (raw == null) return ""
            val bytes = ByteArray(15)
            var usados = 0
            var i = 0
            while (i < raw.length && usados + 5 < 16) {
                var c = raw[i++].code
                if (c in 0xD800 until 0xDC00 && i < raw.length && raw[i].code in 0xDC00 until 0xE000) {
                    c = 0x10000 + ((c - 0xD800) shl 10) + (raw[i++].code - 0xDC00)
                }
                // Later strcmp/snprintf stop at the first NUL in the native buffer.
                if (c == 0) break
                when {
                    c < 0x80 -> bytes[usados++] = c.toByte()
                    c < 0x800 -> {
                        bytes[usados++] = (0xC0 or (c shr 6)).toByte()
                        bytes[usados++] = (0x80 or (c and 0x3F)).toByte()
                    }
                    c < 0x10000 -> {
                        bytes[usados++] = (0xE0 or (c shr 12)).toByte()
                        bytes[usados++] = (0x80 or ((c shr 6) and 0x3F)).toByte()
                        bytes[usados++] = (0x80 or (c and 0x3F)).toByte()
                    }
                    else -> {
                        bytes[usados++] = (0xF0 or (c shr 18)).toByte()
                        bytes[usados++] = (0x80 or ((c shr 12) and 0x3F)).toByte()
                        bytes[usados++] = (0x80 or ((c shr 6) and 0x3F)).toByte()
                        bytes[usados++] = (0x80 or (c and 0x3F)).toByte()
                    }
                }
            }
            val recebido = String(bytes, 0, usados, Charsets.ISO_8859_1)
            if (recebido == "und" || recebido == "unknown" || recebido == "zxx") return ""
            return recebido.take(7)
        }

        // Match the native byte-wise ASCII language codes without locale-dependent
        // Unicode folding, trimming, ranking or Media3 preferred-language scoring.
        private fun minusculasAscii(codigo: String): String = buildString(codigo.length) {
            for (c in codigo) append(if (c in 'A'..'Z') (c.code + 32).toChar() else c)
        }

        private fun familia(codigo: String): String {
            val baixo = minusculasAscii(codigo)
            familias[baixo]?.let { return it }
            return baixo.takeWhile { it != '-' && it != '_' }.take(7)
        }

        // codigo is already a native published byte key. The request preference
        // comes from C's ling_audio(); encode it as the same UTF-8 byte key.
        private fun casa(codigo: String, pref: String): Boolean {
            if (pref.isEmpty()) return true
            if (codigo.isEmpty()) return false
            val p = String(pref.toByteArray(Charsets.UTF_8), Charsets.ISO_8859_1).substringBefore('\u0000')
            if (p.isEmpty()) return true
            if (minusculasAscii(codigo) == minusculasAscii(p)) return true
            val a = familia(codigo)
            val b = familia(p)
            if (a == b) return true
            if (a == "sh" || b == "sh") {
                val outro = if (a == "sh") b else a
                return outro == "hr" || outro == "sr" || outro == "bs"
            }
            return false
        }

        companion object {
            // Exact immutable familia() aliases from src/linguas.c. No selector,
            // player, selection parameters or mutable lifecycle state is shared.
            private val familias = mapOf(
                "pob" to "pt", "por" to "pt", "ptb" to "pt", "pt-br" to "pt", "pt_br" to "pt", "br" to "pt",
                "eng" to "en", "en-us" to "en", "en_us" to "en", "en-gb" to "en", "en_gb" to "en",
                "spa" to "es", "esp" to "es", "fre" to "fr", "fra" to "fr", "ger" to "de", "deu" to "de",
                "ita" to "it", "jpn" to "ja", "kor" to "ko", "chi" to "zh", "zho" to "zh",
                "rus" to "ru", "ara" to "ar", "hin" to "hi", "dut" to "nl", "nld" to "nl",
                "swe" to "sv", "nor" to "no", "dan" to "da", "fin" to "fi", "pol" to "pl",
                "tur" to "tr", "heb" to "he", "tha" to "th", "cze" to "cs", "gre" to "el",
                "hun" to "hu", "rum" to "ro", "ron" to "ro", "ukr" to "uk", "vie" to "vi", "ind" to "id",
                "ces" to "cs", "ell" to "el", "slk" to "sk", "slo" to "sk", "bul" to "bg",
                "msa" to "ms", "may" to "ms", "srp" to "sr", "scc" to "sr", "hrv" to "hr",
                "scr" to "hr", "slv" to "sl", "est" to "et", "lav" to "lv", "lit" to "lt",
                "cat" to "ca", "eus" to "eu", "baq" to "eu", "glg" to "gl", "isl" to "is",
                "ice" to "is", "fas" to "fa", "per" to "fa", "fil" to "tl", "tgl" to "tl",
                "nob" to "no", "nno" to "no", "nb" to "no", "nn" to "no", "iw" to "he",
                "chs" to "zh", "cht" to "zh", "zht" to "zh", "zhe" to "zh", "ze" to "zh",
                "pb" to "pt", "ptbr" to "pt", "spn" to "es", "ea" to "es",
                "jp" to "ja", "cz" to "cs", "du" to "nl", "gr" to "el", "in" to "id", "ma" to "ms",
                "bos" to "bs", "hbs" to "sh"
            )
        }
    }

    private class RecursosPlayer(val carga: CargaPlayer, val alvoMs: Int, val idiomaAudio: String,
                                 val stereoDownmix: Boolean) {
        lateinit var p: ExoPlayer
        val saidaAtraso = if (BuildConfig.NUVIO_AUDIO_DELAY_EXPERIMENT) SaidaAtrasoAudio() else null
        val escolha = EscolhaAudio()
        var seletor: SeletorPar? = null
        lateinit var origem: OrigemPlayer
        lateinit var rede: (Long) -> DataSource.Factory
        lateinit var renderizadores: androidx.media3.exoplayer.DefaultRenderersFactory
        lateinit var fabricaMidia: DefaultMediaSourceFactory
        // Servidor desta sessao ignora Range (ParaleloDataSource marca; os
        // extratores leem): MKV toca sem buscar o Cues no fim do arquivo.
        val semRange = SessaoSemRange()
        var destinos = DestinosAddon()
        var redeDestinos = 0L
        var fontePrecarregada: PreloadMediaSource? = null
        var httpPreparo: HttpPreparo? = null
        var fioPreparo: HandlerThread? = null
        var seletorPreparo: DefaultTrackSelector? = null
        var capacidadesPreparo: androidx.media3.exoplayer.RendererCapabilitiesList? = null
        var bandaPreparo: DefaultBandwidthMeter? = null
        var liberado = false
        @Volatile var adotado = carga.adotada
        @Volatile var audioFormato = AudioSyncTap.FMT_NENHUM
        @Volatile var sessaoAdotada = 0
        @Volatile var velocidadePcm = false
        val proc = GanhoAudioProcessor().also { it.normalizar = normalizarVolume }
        val noite = NoiteAudioProcessor()
        var reserva: ReservaAudio? = null
        // A trilha mais recente do sink, para perguntar a rota real.
        @Volatile var trilha: java.lang.ref.WeakReference<android.media.AudioTrack>? = null
        val tap = AudioSyncTap(
            { pcm, n, pts -> if (adotado) try { nativeAudioPcm(pcm, n, pts) } catch (_: UnsatisfiedLinkError) {} },
            { fmt ->
                audioFormato = fmt
                if (adotado) try { nativeAudioEstado(fmt) } catch (_: UnsatisfiedLinkError) {}
            }
        )
        var cache: CacheMidia? = null
        var cacheEstado = CacheSessao.DESLIGADO
        fun construido() = ::p.isInitialized
        fun promover(token: Long) {
            origem.fabrica = rede(token)
            carga.adotada = true
            adotado = true
        }
    }

    private class Preparo(val token: Int, val pedido: Int, val rede: Long, val url: String, val cab: String,
                          val inicioMs: Int, val fracao: Int, val buffer: Int, val cacheMb: Int, val proximo: Boolean = false,
                          val idiomaAudio: String = "", val kbps: Int = 0) {
        var recursos: RecursosPlayer? = null
        var ouvinte: Player.Listener? = null
        var analitico: AnalyticsListener? = null
        @Volatile var fracaoPendente = if (inicioMs <= 0) fracao else 0
        @Volatile var inicioAceito = false
        @Volatile var doInicio = false   // o percentual caiu ate o piso: pronto em 0, sem ponto aplicado
        @Volatile var posicaoFonteMs = inicioMs.toLong()
        @Volatile var duracaoFonteMs = C.TIME_UNSET
        @Volatile var fonteBusca = false
        @Volatile var faixasFonteProntas = false
        @Volatile var bufferFonteMs = -1L
        var decoderDv = false
    }

    private fun preparoAtual(s: Preparo) = preparo === s && s.pedido == pedidosPreparo.get() && s.rede == redeLivre
    private fun publicarPreparo(s: Preparo, estado: Int) {
        synchronized(travaPreparo) {
            if (preparoAtual(s) && consultaPreparo.token == s.token)
                consultaPreparo = ConsultaPreparo(s.token, estado)
        }
    }

    private fun soltarPreparo() {
        val s = preparo ?: return
        preparo = null
        val r = s.recursos ?: return
        if (r.construido()) {
            try { s.ouvinte?.let { r.p.removeListener(it) } } catch (_: Exception) {}
            try { s.analitico?.let { r.p.removeAnalyticsListener(it) } } catch (_: Exception) {}
        }
        soltarRecursosPreparo(r)
    }

    private fun liberarFontePreparo(r: RecursosPlayer) {
        r.fontePrecarregada?.releasePreloadMediaSource()
        val fio = r.fioPreparo ?: return
        Handler(fio.looper).post {
            r.seletorPreparo?.release()
            r.capacidadesPreparo?.release()
            (r.carga.allocator as? DefaultAllocator)?.reset()
            fio.quitSafely()
        }
    }

    private fun soltarRecursosPreparo(r: RecursosPlayer) {
        if (r.liberado) return
        r.liberado = true
        r.adotado = false
        r.carga.cancelada = true
        if (r.construido()) liberarEmFundo(r.p, null) { liberarFontePreparo(r) }
        else liberarFontePreparo(r)
        r.cache?.liberar()
        r.reserva?.let { principal.post { it.liberar() } }
        r.reserva = null
    }

    @JvmOverloads @JvmStatic fun preparar(url: String, cabecalhos: String, inicioMs: Int, fracao: Int,
                           token: Int, buffer: Int, cacheMb: Int, idiomaAudio: String = "", kbps: Int = 0) {
        enfileirarPreparo(url, cabecalhos, inicioMs, fracao, token, buffer, cacheMb, false, idiomaAudio, kbps)
    }

    @JvmOverloads @JvmStatic fun prepararProximo(url: String, cabecalhos: String, inicioMs: Int, fracao: Int,
                                  token: Int, buffer: Int, cacheMb: Int, idiomaAudio: String = "", kbps: Int = 0) {
        enfileirarPreparo(url, cabecalhos, inicioMs, fracao, token, buffer, cacheMb, true, idiomaAudio, kbps)
    }

    private fun enfileirarPreparo(url: String, cabecalhos: String, inicioMs: Int, fracao: Int,
                                 token: Int, buffer: Int, cacheMb: Int, proximo: Boolean, idiomaAudio: String, kbps: Int) {
        if (token <= 0 || url.isEmpty() || limitedNext) return
        val rede: Long
        val pedido = synchronized(travaPreparo) {
            rede = redeLivre
            if (rede == 0L) return
            val n = pedidosPreparo.incrementAndGet()
            consultaPreparo = ConsultaPreparo(token, 1)
            n
        }
        principal.post {
            if (pedido != pedidosPreparo.get()) return@post
            soltarPreparo()
            val s = Preparo(token, pedido, rede, url, cabecalhos, inicioMs.coerceAtLeast(0),
                if (inicioMs > 0) 0 else fracao.coerceIn(0, 9999), buffer.coerceIn(0, 256), cacheMb.coerceIn(0, 1024), proximo, idiomaAudio, kbps.coerceIn(0, 400_000))
            preparo = s
            prepararMain(s, SystemClock.elapsedRealtime())
        }
    }

    private fun prepararMain(s: Preparo, espera: Long) {
        if (!preparoAtual(s)) return
        soltarAdiado()
        val act = activity
        if (!s.proximo && liberacoesEmCurso.get() > 0 && SystemClock.elapsedRealtime() - espera < 3000L) {
            principal.postDelayed({ prepararMain(s, espera) }, 25)
            return
        }
        if (act == null || (!s.proximo && (player != null || liberacoesEmCurso.get() > 0))) {
            Log.i(TAG, "[preparo] cancelado motivo=ocupado")
            publicarPreparo(s, 0)
            soltarPreparo()
            return
        }
        try {
            val r = criarPlayer(act, s.url, s.cab, s.buffer, s.cacheMb, true, 0, !s.proximo, s.idiomaAudio, kbps = s.kbps)
            s.recursos = r
            r.carga.redeDoPreparo = s.rede
            if (s.proximo) {
                prepararFonteProxima(act, s, r)
                agendarPrazoPreparo(s)
                return
            }
            r.origem.fichaDoInicio = s.inicioMs == 0 && s.fracao == 0 && s.cacheMb == 0
            val p = r.p
            p.volume = 0f
            p.playWhenReady = false
            val ouv = object : Player.Listener {
                override fun onTimelineChanged(timeline: Timeline, reason: Int) {
                    if (!preparoAtual(s) || s.fracaoPendente <= 0) return
                    if (p.isCurrentMediaItemLive) { s.fracaoPendente = 0; return }
                    val d = p.duration
                    if (d == C.TIME_UNSET || d <= 1000L || !p.isCurrentMediaItemSeekable) return
                    val alvo = pontoDaFracao(d, s.fracaoPendente, nativeRetomarMinMs())
                    s.fracaoPendente = 0
                    if (alvo <= 0L) { s.doInicio = true; return }
                    try { p.seekTo(alvo); s.inicioAceito = true }
                    catch (e: Exception) { Log.w(TAG, "preparo: retomada recusada: $e") }
                }
                override fun onPlaybackStateChanged(state: Int) {
                    if (!preparoAtual(s)) return
                    if (state == Player.STATE_READY) {
                        if (s.fracao > 0 && !s.inicioAceito && !s.doInicio) {
                            publicarPreparo(s, -1)
                            soltarPreparo()
                        } else publicarPreparo(s, 2)
                    } else if (state == Player.STATE_BUFFERING) publicarPreparo(s, 1)
                    else if (state == Player.STATE_ENDED) {
                        publicarPreparo(s, -1)
                        soltarPreparo()
                    }
                }
                override fun onPlayerError(error: PlaybackException) {
                    if (!preparoAtual(s)) return
                    Log.w(TAG, "[preparo] falhou: ${error.errorCodeName}")
                    publicarPreparo(s, -1)
                    soltarPreparo()
                }
            }
            val ana = object : AnalyticsListener {
                override fun onVideoDecoderInitialized(eventTime: AnalyticsListener.EventTime, decoderName: String,
                                                       initializedTimestampMs: Long, initializationDurationMs: Long) {
                    if (preparoAtual(s)) s.decoderDv = decoderDolby(decoderName)
                }
            }
            s.ouvinte = ouv; s.analitico = ana
            p.addListener(ouv); p.addAnalyticsListener(ana)
            val item = itemMidia(s.url)
            if (s.inicioMs > 0) { p.setMediaItem(item, s.inicioMs.toLong()); s.inicioAceito = true }
            else p.setMediaItem(item)
            p.prepare()
            Log.i(TAG, "[preparo] iniciado tipo=ficha")
            agendarPrazoPreparo(s)
        } catch (e: Exception) {
            Log.w(TAG, "[preparo] criar: ${e.javaClass.simpleName}")
            publicarPreparo(s, -1)
            soltarPreparo()
        }
    }

    private fun agendarPrazoPreparo(s: Preparo) {
        principal.postDelayed({
            if (preparoAtual(s) && consultaPreparo.estado == 1) {
                Log.i(TAG, "[preparo] cancelado motivo=prazo")
                publicarPreparo(s, 0)
                soltarPreparo()
            }
        }, PREPARO_ESPERA_MS)
    }

    private class FonteComDuracao(fonte: MediaSource, private val receber: (Timeline) -> Unit) : WrappingMediaSource(fonte) {
        override fun onChildSourceInfoRefreshed(newTimeline: Timeline) {
            receber(newTimeline)
            super.onChildSourceInfoRefreshed(newTimeline)
        }
    }

    private fun prepararFonteProxima(act: Activity, s: Preparo, r: RecursosPlayer) {
        // Sample queues only. Capabilities must have their own descriptors:
        // querying a live audio renderer would enter the current AudioSink from
        // this other looper. These renderers are never enabled, so they create
        // no MediaCodec, AudioTrack, Surface, focus or playback callbacks.
        val fio = HandlerThread("nv-next-preload").apply { start() }
        r.fioPreparo = fio
        val h = Handler(fio.looper)
        val banda = DefaultBandwidthMeter.Builder(act).build() // do not change current playback's ABR meter
        r.bandaPreparo = banda
        val seletor = SeletorAudioPreparo(act, s.idiomaAudio, EscolhaAudio())
        seletor.init({}, banda)
        seletor.parameters = seletor.parameters.buildUpon().setTrackTypeDisabled(C.TRACK_TYPE_TEXT, true).build()
        r.seletorPreparo = seletor
        val descritores = androidx.media3.exoplayer.DefaultRenderersFactory(act)
            .setExtensionRendererMode(androidx.media3.exoplayer.DefaultRenderersFactory.EXTENSION_RENDERER_MODE_ON)
            .setEnableDecoderFallback(true)
        val lista = DefaultRendererCapabilitiesList.Factory(descritores).createRendererCapabilitiesList()
        r.capacidadesPreparo = lista
        val capacidades: Array<RendererCapabilities> = lista.rendererCapabilities
        val fonte = FonteComDuracao(r.fabricaMidia.createMediaSource(itemMidia(s.url))) { timeline ->
            if (!timeline.isEmpty) {
                val w = timeline.getWindow(0, Timeline.Window())
                s.duracaoFonteMs = w.durationMs
                s.fonteBusca = w.isSeekable && !w.isLive
            }
        }
        fun falhou() {
            principal.post {
                if (preparoAtual(s)) { publicarPreparo(s, -1); soltarPreparo() }
            }
        }
        // true: o ponto e o comeco, que o periodo preliminar ja carrega; segue nele.
        fun retomar(mediaSource: PreloadMediaSource): Boolean {
            val d = s.duracaoFonteMs
            if (!s.fonteBusca || d == C.TIME_UNSET || d <= 1000L) { falhou(); return false }
            s.posicaoFonteMs = pontoDaFracao(d, s.fracaoPendente, nativeRetomarMinMs())
            s.fracaoPendente = 0
            if (s.posicaoFonteMs <= 0L) { s.doInicio = true; return true }
            s.inicioAceito = true
            s.faixasFonteProntas = false
            s.bufferFonteMs = -1L
            // The preliminary progressive period has read the container. Stop
            // its preload callback first, then create the exact-position period
            // against the same prepared source on an independent handler.
            h.post { if (preparoAtual(s) && !r.adotado) mediaSource.preload(s.posicaoFonteMs * 1000L) }
            return false
        }
        val controle = object : PreloadMediaSource.PreloadControl {
            override fun onSourcePrepared(mediaSource: PreloadMediaSource): Boolean {
                if (!preparoAtual(s)) return false
                return if (s.fracaoPendente > 0 && s.duracaoFonteMs != C.TIME_UNSET) retomar(mediaSource) else true
            }
            override fun onTracksSelected(mediaSource: PreloadMediaSource): Boolean {
                if (!preparoAtual(s)) return false
                if (s.fracaoPendente > 0 && !retomar(mediaSource)) return false
                s.faixasFonteProntas = true
                if (s.inicioMs > 0) s.inicioAceito = s.fonteBusca
                return true
            }
            override fun onContinueLoadingRequested(mediaSource: PreloadMediaSource, bufferedDurationUs: Long): Boolean {
                if (!preparoAtual(s)) return false
                val cheio = r.carga.cheio()
                if (s.faixasFonteProntas && s.fracaoPendente == 0 && bufferedDurationUs >= 0L)
                    s.bufferFonteMs = bufferedDurationUs / 1000
                if (s.faixasFonteProntas && s.fracaoPendente == 0 && (bufferedDurationUs >= 2_500_000L || cheio))
                    publicarPreparo(s, 2)
                return !cheio && bufferedDurationUs < PREPARO_MAX_US
            }
            override fun onLoadedToTheEndOfSource(mediaSource: PreloadMediaSource) {
                if (s.faixasFonteProntas && s.fracaoPendente == 0) publicarPreparo(s, 2) else falhou()
            }
            override fun onUsedByPlayer(mediaSource: PreloadMediaSource) { /* retain queues until player creates its period */ }
            override fun onPreloadError(error: PreloadException, mediaSource: PreloadMediaSource) {
                Log.w(TAG, "[preparo] proximo falhou: ${error.javaClass.simpleName}")
                falhou()
            }
        }
        r.fontePrecarregada = PreloadMediaSource.Factory(r.fabricaMidia, controle, seletor, banda,
            capacidades, r.carga.allocator, fio.looper).createMediaSource(fonte)
        r.fontePrecarregada!!.preload(s.inicioMs.toLong() * 1000L)
        // A large adaptive chunk may be paused at the byte ceiling before its
        // loading callback returns. The selected sample queues still qualify.
        val observar = object : Runnable {
            override fun run() {
                if (!preparoAtual(s)) return
                if (s.faixasFonteProntas && s.fracaoPendente == 0 && r.carga.cheio()) publicarPreparo(s, 2)
                principal.postDelayed(this, TIQUE_MS)
            }
        }
        principal.postDelayed(observar, TIQUE_MS)
        Log.i(TAG, "[preparo] iniciado tipo=proximo")
    }

    // Sobra conexao para aquecer a outra versao do mesmo arquivo.
    @JvmStatic fun segurarCarga(sim: Int) { principal.post { recursosAtuais?.carga?.segurada = sim != 0 } }

    @JvmStatic fun prepararEstado(token: Int): Int {
        val c = consultaPreparo
        return if (token > 0 && c.token == token) c.estado else 0
    }

    @JvmStatic fun cancelarPreparo(token: Int) {
        val pedido = synchronized(travaPreparo) {
            if (token != 0 && token != consultaPreparo.token) return
            val n = pedidosPreparo.incrementAndGet()
            consultaPreparo = ConsultaPreparo(0, 0)
            n
        }
        principal.post { if (pedido == pedidosPreparo.get()) soltarPreparo() }
    }

    @JvmOverloads @JvmStatic fun abrirPreparada(url: String, cabecalhos: String, inicioMs: Int, fracao: Int,
                                 geracao: Int, token: Int, idiomaAudio: String = "", pausado: Boolean = false) {
        val pedido = pedidos.incrementAndGet()
        val preparoPedido = synchronized(travaPreparo) {
            val n = pedidosPreparo.incrementAndGet()
            consultaPreparo = ConsultaPreparo(0, 0) // a token can be consumed once
            n
        }
        principal.post {
            if (pedido != pedidos.get()) return@post
            val s = preparo
            val inicio = inicioMs.coerceAtLeast(0)
            val f = if (inicio > 0) 0 else fracao.coerceIn(0, 9999)
            val r = s?.recursos
            val recusa = when {
                preparoPedido != pedidosPreparo.get() -> "cancelado"
                s == null || r == null -> "ausente"
                s.rede != redeLivre -> "rede"
                s.token != token -> "pedido"
                s.url != url || s.cab != cabecalhos -> "fonte"
                s.inicioMs != inicio || s.fracao != f -> "ponto"
                s.idiomaAudio != idiomaAudio || doadorProximo != null ||
                    r.stereoDownmix != nativeStereoDownmix() -> "audio"
                s.buffer != bufferPreset || s.cacheMb != cacheMbPedido -> "configuracao"
                r.construido() && r.p.playerError != null -> "erro"
                f != 0 && !s.inicioAceito && !s.doInicio && s.fracaoPendente <= 0 -> "retomada"
                else -> null
            }
            if (recusa == null && s != null && r != null) {
                preparo = null
                if (r.construido()) {
                    s.ouvinte?.let { r.p.removeListener(it) }
                    s.analitico?.let { r.p.removeAnalyticsListener(it) }
                }
                abrirMain(url, cabecalhos, false, inicio, geracao, pedido, f, preparada = s, pausado = pausado)
            } else {
                if (token > 0) Log.i(TAG, "[preparo] recusado motivo=$recusa")
                soltarPreparo()
                abrirMain(url, cabecalhos, false, inicio, geracao, pedido, f, pausado = pausado)
            }
        }
    }

    // Pause belongs to this exact open, before prepare or warm adoption can play.
    @JvmStatic fun abrirPausada(url: String, cabecalhos: String, inicioMs: Int, fracao: Int,
                               geracao: Int, token: Int, idiomaAudio: String) {
        abrirPreparada(url, cabecalhos, inicioMs, fracao, geracao, token, idiomaAudio, true)
    }

    // --- ciclo de vida (NuvioActivity) ---------------------------------------

    // UI-thread mode changes use the same coordinate policy as the native canvas.
    fun interfaceModo(mobile: Boolean) {
        interfaceMobile = mobile
        reaplicarJanela()
    }

    // onCreate, DEPOIS do super.onCreate (a libmain.so ja carregada pelo SDL).
    @JvmStatic
    fun iniciar(activity: Activity, camada: FrameLayout) {
        this.activity = activity
        this.camada = camada
        // F07: seek cache folders of a process that died (crash, kill) go now.
        CacheMidia.limparSobras(activity.cacheDir)
        novaSuperficie(activity)
        // A camada so tem tamanho depois do layout: reaplica a janela quando mudar.
        camada.addOnLayoutChangeListener { _, l, t, r, b, ol, ot, or2, ob ->
            if (r - l != or2 - ol || b - t != ob - ot) reaplicarJanela()
        }
        SyncLog.sink = ::nativeAudioLog
        try { nativeIniciar() } catch (e: UnsatisfiedLinkError) {
            Log.w(TAG, "nativeIniciar sem a lib ainda; o C acha a classe pelo ClassLoader da Activity: $e")
        }
        informarTela(activity)
        informarAudio(activity)
        informarSaidas(activity)
        val audio = activity.getSystemService(android.content.Context.AUDIO_SERVICE) as android.media.AudioManager
        audio.registerAudioDeviceCallback(object : android.media.AudioDeviceCallback() {
            override fun onAudioDevicesAdded(devices: Array<out android.media.AudioDeviceInfo>) { informarAudio(activity); informarSaidas(activity) }
            override fun onAudioDevicesRemoved(devices: Array<out android.media.AudioDeviceInfo>) { informarAudio(activity); informarSaidas(activity) }
        }, principal)
        val d = decoders4k
        try { nativeDecoder4k(d[0], d[1], d[2], d[3]) }
        catch (e: UnsatisfiedLinkError) { Log.w(TAG, "decoder4k sem lib: $e") }
    }

    // Capacidade HDR/Dolby Vision da tela, para o automatico de fontes. Lista
    // vazia ou erro = -1 (desconhecido); nunca assume que a tela NAO tem HDR.
    private fun informarTela(activity: Activity) {
        try {
            @Suppress("DEPRECATION")
            var tipos = activity.windowManager.defaultDisplay.hdrCapabilities?.supportedHdrTypes
            if (tipos == null || tipos.isEmpty()) {
                // Alguns aparelhos (ex.: Google TV em modo basico) deixam o
                // default display sem tipos HDR; o painel real aparece pelo
                // DisplayManager. Qualquer display com tipos conta (#759).
                val dm = activity.getSystemService(Context.DISPLAY_SERVICE) as? android.hardware.display.DisplayManager
                var unidos = intArrayOf()
                for (d in dm?.displays ?: emptyArray()) {
                    val t = d.hdrCapabilities?.supportedHdrTypes ?: continue
                    if (t.isNotEmpty()) unidos = (unidos.toList() + t.toList()).toIntArray()
                }
                if (unidos.isNotEmpty()) tipos = unidos.distinct().toIntArray()
            }
            if (tipos == null || tipos.isEmpty()) {
                Log.i(TAG, "[tv] hdr types empty -> hdr=-1 dv=-1 (#759)")
                nativeTela(-1, -1)
                return
            }
            val decoderDv = android.media.MediaCodecList(android.media.MediaCodecList.REGULAR_CODECS)
                .codecInfos.any { !it.isEncoder && it.supportedTypes.any { mime -> mime.equals("video/dolby-vision", true) } }
            val dv = if (decoderDv) {
                if (tipos.contains(android.view.Display.HdrCapabilities.HDR_TYPE_DOLBY_VISION)) 1 else -1
            } else 0
            nativeTela(1, dv)
        } catch (e: Throwable) {
            Log.w(TAG, "informarTela: $e")
            nativeTela(-1, -1)   // #759: unknown display must not hide HDR sources
        }
    }

    // Saidas ligadas e, quando o sistema diz, por onde a midia sai.
    private fun informarSaidas(activity: Activity) {
        if (!BuildConfig.NUVIO_AUDIO_DELAY_EXPERIMENT) return
        try {
            val manager = activity.getSystemService(android.content.Context.AUDIO_SERVICE) as android.media.AudioManager
            val saidas = SaidaSom.lista(manager)
            nativeAudioSaidas(IntArray(saidas.size) { saidas[it].first }, Array(saidas.size) { saidas[it].second },
                SaidaSom.provavel(manager, recursosAtuais?.trilha?.get()))
        } catch (e: Throwable) {
            Log.w(TAG, "informarSaidas: $e")
        }
    }

    // Effective audio support includes the bundled FFmpeg renderer and the
    // current receiver. An unavailable query is unknown, never a negative.
    private fun informarAudio(activity: Activity) {
        val mimes = arrayOf("audio/true-hd", "audio/vnd.dts", "audio/vnd.dts.hd", "audio/eac3", "audio/ac3")
        val encodings = intArrayOf(14, 7, 8, 6, 5)
        val caps = IntArray(5) { -1 }
        try {
            val codecs = android.media.MediaCodecList(android.media.MediaCodecList.REGULAR_CODECS).codecInfos
            val manager = activity.getSystemService(android.content.Context.AUDIO_SERVICE) as android.media.AudioManager
            val outputs = manager.getDevices(android.media.AudioManager.GET_DEVICES_OUTPUTS)
            for (i in mimes.indices) {
                val decode = codecs.any { !it.isEncoder && it.supportedTypes.any { mime -> mime.equals(mimes[i], true) } }
                val ffmpeg = try {
                    val cls = Class.forName("androidx.media3.decoder.ffmpeg.FfmpegLibrary")
                    cls.getMethod("supportsFormat", String::class.java).invoke(null, mimes[i]) == true
                } catch (_: Throwable) { false }
                var passthrough = outputs.any { it.encodings.contains(encodings[i]) }
                if (android.os.Build.VERSION.SDK_INT >= 29) {
                    val format = android.media.AudioFormat.Builder().setEncoding(encodings[i])
                        .setSampleRate(48000).setChannelMask(android.media.AudioFormat.CHANNEL_OUT_5POINT1).build()
                    val attributes = android.media.AudioAttributes.Builder().setUsage(android.media.AudioAttributes.USAGE_MEDIA)
                        .setContentType(android.media.AudioAttributes.CONTENT_TYPE_MOVIE).build()
                    passthrough = passthrough || android.media.AudioTrack.isDirectPlaybackSupported(format, attributes)
                }
                caps[i] = if (decode || ffmpeg || passthrough) 1 else if (codecs.isNotEmpty() && outputs.isNotEmpty()) 0 else -1
            }
            nativeAudioCap(caps[0], caps[1], caps[2], caps[3], caps[4])
        } catch (e: Throwable) {
            try { nativeAudioCap(-1,-1,-1,-1,-1) } catch (_: Throwable) { }
            Log.w(TAG, "informarAudio: capability query unavailable")
        }
    }

    // #409: uma consulta por processo, independente da resolucao da tela.
    // 24 fps e o piso UHD de filme; nao promete 4K60 nem suporte a todo perfil.
    private val decoders4k: IntArray by lazy {
        val mimes = arrayOf("video/hevc", "video/avc", "video/x-vnd.on2.vp9", "video/av01")
        val resultado = IntArray(4) { -1 }
        try {
            val codecs = android.media.MediaCodecList(android.media.MediaCodecList.REGULAR_CODECS).codecInfos
            if (codecs.isEmpty()) return@lazy resultado
            for ((i, mime) in mimes.withIndex()) {
                var suporta = false
                var incerto = false
                for (codec in codecs) {
                    try {
                        val nome = codec.name.lowercase(java.util.Locale.ROOT)
                        if (codec.isEncoder || nome.endsWith(".secure") ||
                            nome.startsWith("omx.google.") || nome.startsWith("c2.android.") ||
                            nome.startsWith("c2.google.") || nome.contains(".sw.") ||
                            (android.os.Build.VERSION.SDK_INT >= 29 && codec.isSoftwareOnly)) continue
                        if (!codec.supportedTypes.any { it.equals(mime, ignoreCase = true) }) continue
                        val v = codec.getCapabilitiesForType(mime).videoCapabilities
                        if (v == null) { incerto = true; continue }
                        if (v.isSizeSupported(3840, 2160) && v.areSizeAndRateSupported(3840, 2160, 24.0)) {
                            suporta = true
                            break
                        }
                    } catch (e: Exception) { incerto = true; Log.w(TAG, "decoder4k $mime: $e") }
                }
                resultado[i] = if (suporta) 1 else if (incerto) -1 else 0
            }
        } catch (e: Exception) { Log.w(TAG, "decoder4k: $e") }
        resultado
    }

    // onPause: pausa (o C fica sabendo pelo evento 3) e guarda a posicao; o
    // player continua vivo para o onResume nao precisar de nada.
    @JvmStatic
    fun pausarPeloSistema() {
        cancelarPreparo(0)
        // Cancel queued opens but retain callbacks of the current paused session.
        val aindaAtual = pedidoAtivo == pedidos.get()
        val pedido = pedidos.incrementAndGet()
        if (aindaAtual) pedidoAtivo = pedido
        try { player?.pause() } catch (e: Exception) { Log.w(TAG, "pausarPeloSistema: $e") }
        // A tela volta ao modo dela enquanto o app esta fora: um player retido
        // nao segura o painel em 24 Hz com a home em cima.
        afrRestaurar()
    }

        // onDestroy: solta player e superficie.
    @JvmStatic
    fun encerrar() {
        cancelarPreparo(0)
        soltarPreparo()
        pedidos.incrementAndGet()
        liberar()
        afrRestaurar()
        esquecerQuadro(); CacheMidia.descartar("app exit")
        val sv = superficie
        if (sv != null) (sv.parent as? FrameLayout)?.removeView(sv)
        superficie = null
        camada = null
        activity = null
    }

    // --- chamadas do C (qualquer fio) -----------------------------------------

    /** Antes de abrir ou preparar: o destino que a verificação acabou de ver. */
    @JvmStatic fun destinoConferido(url: String, cabecalhos: String, fim: String) {
        if (ParaleloDataSource.serve(Uri.parse(url))) ultimoDestino.conferido(url, cabecalhos, redeLivre, fim)
    }
    /** O C desistiu desta fonte (prazo, travada, troca): ela nao volta ao mesmo no do CDN. */
    @JvmStatic fun destinoEsquecer(url: String) { ultimoDestino.largar(url) }
    @JvmStatic fun abrir(url: String, cabecalhos: String) { abrirPosicao(url, cabecalhos, 0, 0) }
    @JvmStatic fun abrirPosicao(url: String, cabecalhos: String, inicioMs: Int, geracao: Int) {
        cancelarPreparo(0)
        val pedido = pedidos.incrementAndGet()
        principal.post {
            if (pedido == pedidos.get()) abrirMain(url, cabecalhos, false, inicioMs.coerceAtLeast(0), geracao, pedido)
        }
    }
    @JvmStatic fun abrirRetomada(url: String, cabecalhos: String, inicioMs: Int, fracao: Int, geracao: Int) {
        cancelarPreparo(0)
        val pedido = pedidos.incrementAndGet()
        principal.post {
            if (pedido == pedidos.get())
                abrirMain(url, cabecalhos, false, inicioMs.coerceAtLeast(0), geracao, pedido, fracao.coerceIn(0, 9999))
        }
    }
    @JvmStatic fun parar() {
        cancelarPreparo(0)
        val pedido = pedidos.incrementAndGet()
        principal.post { if (pedido == pedidos.get()) liberar() }
    }
    // O trailer que sai de cena: some na hora, mas o decoder so e solto depois
    // da animacao de quem o fechou (ver ADIA_SOLTAR_MS).
    @JvmStatic fun pararDepois() {
        cancelarPreparo(0)
        val pedido = pedidos.incrementAndGet()
        principal.post { if (pedido == pedidos.get()) liberar(adiar = true) }
    }
    @Volatile private var pausaPedida = false
    @Volatile private var miniaturaTocou = false
    @Volatile private var miniaturaTocando = false
    @Volatile internal var thumbnailAllocatedBytes = -1L
    @Volatile internal var thumbnailTargetBytes = -1L
    @Volatile internal var thumbnailBufferStable = false
    private val thumbnailBufferHealth = ThumbnailBufferHealth()
    @Volatile internal var thumbnailBufferMs = -1L
    @Volatile internal var thumbnailState = 0
    @Volatile internal var thumbnailPlaying = false
    @Volatile internal var thumbnailSourceOpen = false
    @Volatile internal var thumbnailSourceEpoch = 0L
    @Volatile internal var thumbnailPlayWhenReady = true
    @Volatile internal var thumbnailLoading = true
    @Volatile internal var thumbnailHealthAtMs = 0L
    @Volatile internal var thumbnailIncidentAtMs = -1L
    @Volatile internal var thumbnailIncidentCause = ""
    private const val SEEK_FILL_MS = 3000L
    @Volatile private var thumbnailHeadroomSample: ThumbnailHeadroom.Snapshot? = null
    internal fun thumbnailHeadroom(desiredBufferMs: Long): Int {
        val sample = thumbnailHeadroomSample ?: return ThumbnailHeadroom.UNAVAILABLE
        if (!thumbnailSourceOpen) return ThumbnailHeadroom.BLOCKED
        return ThumbnailHeadroom.evaluate(SystemClock.elapsedRealtime(), sample, desiredBufferMs,
            thumbnailIncidentAtMs, thumbnailSourceEpoch)
    }
    internal fun miniaturaPodeCriar(): Boolean = !miniaturaTocando && (!miniaturaTocou || pausaPedida)

    @JvmStatic fun pausar(p: Int) {
        principal.post {
            pausaPedida = p != 0; player?.playWhenReady = !pausaPedida
            // Retomou (usuario ou sessao retida): re-aplica o modo se ele foi
            // restaurado numa saida/pausa do sistema. No-op quando ja bate.
            if (!pausaPedida) afrAplicar()
            if(pausaPedida) AudioFeedDiagnostics.resetContinuity()
        }
    }
    // Episode handoff arms this token before the old visible session closes.
    // Stop only that session; the exact selected preload keeps its queues.
    @JvmStatic fun pararMantendoPreparo(token: Int) {
        val preparoPedido = synchronized(travaPreparo) {
            if (token > 0 && consultaPreparo.token == token) pedidosPreparo.get() else -1
        }
        if (preparoPedido < 0) cancelarPreparo(0)
        val pedido = pedidos.incrementAndGet()
        principal.post {
            if (pedido != pedidos.get()) return@post
            if (preparoPedido < 0 || preparoPedido != pedidosPreparo.get()) {
                cancelarPreparo(0)
                soltarPreparo()
            }
            liberar()
        }
    }
    // Diagnostic only: bounded output-frame samples per user seek, no URL/media ID.
    private class SeekAudit(val id: Int, val session: Int, val targetMs: Long, val sinceMs: Long) {
        val frames = java.util.concurrent.atomic.AtomicInteger()
    }
    private var seekAuditId = 0
    private val seekAudit = java.util.concurrent.atomic.AtomicReference<SeekAudit?>()
    @Volatile private var thumbnailSeekAtMs = Long.MIN_VALUE
    @JvmStatic fun thumbnailSeekRecent(): Boolean =
        SystemClock.elapsedRealtime() - thumbnailSeekAtMs in 0..15_000
    // Muda a cada seek: os cues adiados (onCues com atraso) de antes do seek
    // nao sao mais entregues ao nucleo.
    private val cueGeracao = java.util.concurrent.atomic.AtomicInteger()
    @JvmStatic fun buscar(ms: Int) {
        cueGeracao.incrementAndGet()
        val pedido = pedidos.get()
        principal.post {
            if (pedido == pedidos.get()) {
                val p = player ?: return@post
                val target = ms.coerceAtLeast(0).toLong()
                // Fonte cujo servidor ignora Range (SessaoSemRange) abre sem
                // SeekMap: seekTo nela volta ao 0 (pulo de abertura do PenguPlay,
                // 05/11/2026: o filme recomecou aos 8 s). So nessas sessoes, para
                // nao barrar o seek de uma fonte normal antes da timeline chegar.
                if (recursosAtuais?.semRange?.visto == true && !p.isCurrentMediaItemSeekable) {
                    Log.i(TAG, "[seek-audit] ignored targetMs=$target beforeMs=${p.currentPosition}: source ignores Range, not seekable")
                    ev(EV_SEEK_DESISTIU, geracaoNative, (target / 1000L).coerceAtMost(Int.MAX_VALUE.toLong()).toInt())
                    return@post
                }
                thumbnailSeekAtMs = SystemClock.elapsedRealtime()
                val audit = SeekAudit(++seekAuditId, sessao, target, SystemClock.elapsedRealtime())
                seekAudit.set(audit)
                Log.i(TAG, "[seek-audit] request id=${audit.id} session=$sessao targetMs=$target beforeMs=${p.currentPosition} bufferedMs=${p.bufferedPosition} state=${p.playbackState} toleranceBeforeUs=${p.seekParameters.toleranceBeforeUs} toleranceAfterUs=${p.seekParameters.toleranceAfterUs}")
                relatarAudio(sessao, "seek alvoMs=$ms")
                cobrirDoador(p, target)
                p.seekTo(target)
            }
        }
    }
    @JvmStatic fun volume(pct: Int) { principal.post {
        volumePct = pct.coerceIn(0, 100)
        aplicarGanho()
        relatarPreviewAudio()
    } }
    // F07: cache limit for the NEXT opens (MB, 0 = off) and the session volume
    // 0..200 (above 100 only while the audio is PCM).
    // #338: buffer size in MiB (0 Auto; C already clamped it to free RAM), sticky, read at open.
    @Volatile private var bufferPreset = 0
    @JvmStatic fun buffer(mb: Int) { bufferPreset = mb.coerceIn(0, 256) }
    // Declared kbps of the next open (0 = unknown/trailer), sticky like buffer().
    @Volatile private var kbpsDeclarado = 0
    @JvmStatic fun kbps(k: Int) { kbpsDeclarado = k.coerceIn(0, 400_000) }
    @JvmStatic fun cache(mb: Int) { cacheMbPedido = mb.coerceIn(0, 1024) }
    @JvmStatic fun cacheTitle(id: String) { tituloPedido = id }
    // Profile switch (C side): the kept cache belongs to the old profile.
    @JvmStatic fun descartarGuardado() { principal.post { CacheMidia.descartar("profile switch"); esquecerQuadro() } }
    // 2.1 night mode (NoiteMath levels): read per buffer by every sink.
    @JvmStatic fun noite(nivel: Int) { NoiteAudioProcessor.nivel = NoiteMath.nivel(nivel) }
    @JvmStatic fun ganho(pct: Int) {
        principal.post { ganhoPct = GanhoMath.pct(pct); aplicarGanho() }
    }
    // C reapplies speed after each open; keep PCM policy with that player.
    @JvmStatic fun velocidade(centesimos: Int) {
        val v = centesimos.coerceIn(25, 400) / 100f
        val pedido = pedidos.get()
        principal.post {
            if (pedido != pedidos.get()) return@post
            val p = player ?: return@post
            val r = recursosAtuais ?: return@post
            val pcm = v != 1f
            if (r.velocidadePcm != pcm) {
                val pos = p.currentPosition
                val play = p.playWhenReady
                val sv = superficie
                r.velocidadePcm = pcm
                // Re-select the audio decoder against the new sink capabilities.
                // Media3 1.8 has no surface-preserving stop(); pause, flip PCM policy,
                // and reattach the SurfaceView so the last frame stays visible (#740).
                p.pause()
                p.setPlaybackSpeed(v)
                p.seekTo(pos)
                sv?.let { p.setVideoSurfaceView(it) }
                if (play) p.play() else p.playWhenReady = false
                Log.i(TAG, "[speed] pcm policy flip pos=$pos playWhenReady=$play")
            } else p.setPlaybackSpeed(v)
            Log.i(TAG, "[speed] requested=$v parameters=${p.playbackParameters.speed} pcm=$pcm")
        }
    }
    private val janelaPedido = AtomicInteger()
    // Request -> applied on the UI thread (definida) -> acknowledged after a
    // traversal on a valid surface (aplicada). Lifecycle/layout events drop the
    // acknowledgement and rearm it; the SDL-side query never mutates state.
    @Volatile private var janelaDefinida = -1
    @Volatile private var janelaAplicada = -1
    @Volatile private var janelaSuperficieAplicada: SurfaceView? = null
    private var janelaUltimoPedido: List<Any?>? = null
    // Legenda temporaria (src/legtemp.h): 1 = o som de midia do aparelho esta
    // mudo (ou no zero), 0 = com som, -1 = nao da para saber. Uma TV que muta
    // no proprio painel (CEC, soundbar) nao aparece aqui.
    @JvmStatic fun mudo(): Int = try {
        val audio = activity?.getSystemService(android.content.Context.AUDIO_SERVICE) as? android.media.AudioManager
        when {
            audio == null -> -1
            audio.isStreamMute(android.media.AudioManager.STREAM_MUSIC) -> 1
            audio.isVolumeFixed -> 0
            audio.getStreamVolume(android.media.AudioManager.STREAM_MUSIC) == 0 -> 1
            else -> 0
        }
    } catch (_: Throwable) { -1 }
    @JvmStatic fun janelaPronta(): Boolean {
        val sv = superficie ?: return false
        return !sv.isLayoutRequested && sv.visibility == View.VISIBLE &&
            sv.holder.surface.isValid && !recriando && !recriaAgendada &&
            janelaAplicada == janelaPedido.get() && janelaSuperficieAplicada === sv
    }
    private fun observarJanela(sv: SurfaceView) {
        sv.addOnLayoutChangeListener { _, l, t, r, b, ol, ot, or2, ob ->
            if (superficie === sv && (l != ol || t != ot || r != or2 || b != ob))
                recuperarJanela(sv)
        }
    }
    private fun recuperarJanela(sv: SurfaceView) {
        janelaSuperficieAplicada = null
        // A request still queued confirms itself once applied.
        val pedido = janelaPedido.get()
        if (janelaDefinida == pedido) confirmarJanela(sv, pedido)
    }
    private fun confirmarJanela(sv: SurfaceView, pedido: Int) {
        // A queued request is not a laid-out SurfaceView. Acknowledge only
        // after traversal, and never let an old request acknowledge a new one.
        sv.viewTreeObserver.addOnPreDrawListener(object : android.view.ViewTreeObserver.OnPreDrawListener {
            override fun onPreDraw(): Boolean {
                if (pedido != janelaPedido.get() || superficie !== sv || player == null) {
                    sv.viewTreeObserver.removeOnPreDrawListener(this)
                } else if (!sv.isLayoutRequested && sv.visibility == View.VISIBLE &&
                           sv.holder.surface.isValid && !recriando && !recriaAgendada) {
                    janelaSuperficieAplicada = sv
                    janelaAplicada = pedido
                    sv.viewTreeObserver.removeOnPreDrawListener(this)
                }
                return true
            }
        })
        sv.invalidate()
    }
    @Synchronized @JvmStatic fun janela(x: Int, y: Int, w: Int, h: Int, encaixa: Int) {
        val geometria = listOf(x, y, w, h, encaixa, superficie)
        // Crop retries still apply layout, but unchanged requests keep their acknowledgement.
        val pedido = if (geometria == janelaUltimoPedido) janelaPedido.get() else {
            janelaUltimoPedido = geometria
            janelaPedido.incrementAndGet()
        }
        principal.post {
            definirJanela(x, y, w, h, encaixa != 0)
            janelaDefinida = pedido
            val sv = superficie ?: return@post
            confirmarJanela(sv, pedido)
        }
    }
    @JvmStatic fun escolher(tipo: Int, idx: Int) { principal.post { escolherMain(tipo, idx) } }

    @JvmStatic fun audioSyncArmar(dadosMoveis: Int) {
        principal.post { recursosAtuais?.reserva?.armar(dadosMoveis != 0) }
    }
    @JvmStatic fun audioSyncAssumir(chave: String, idioma: String, inicios: LongArray, fins: LongArray,
                                   textos: Array<String?>) {
        val n = minOf(inicios.size, fins.size, textos.size)
        val falas = List(n) { Triple(inicios[it], fins[it], textos[it].orEmpty()) }
        principal.post { recursosAtuais?.reserva?.assumir(chave, idioma, falas) }
    }
    @JvmStatic fun audioSyncParar() {
        principal.post { recursosAtuais?.reserva?.parar() }
    }

    private fun urlLocal(url: String): Boolean {
        val host = Uri.parse(url).host?.lowercase() ?: return false
        return host == "localhost" || host == "::1" || host == "[::1]" || host.startsWith("127.")
    }

    // --- abrir / liberar ------------------------------------------------------

    // Arquivo deste aparelho (file://, videos do pendrive): o nome nao diz o formato.
    private fun arquivoLocal(url: String) = url.startsWith("file:")

    private fun itemMidia(url: String): MediaItem {
        val baixa = url.lowercase()
        val item = MediaItem.Builder().setUri(url)
        if (arquivoLocal(url)) return item.build()
        if (baixa.contains(".m3u8") || baixa.contains("m3u8?")) item.setMimeType(MimeTypes.APPLICATION_M3U8)
        else if (isMpdUri(url)) item.setMimeType(MimeTypes.APPLICATION_MPD)
        return item.build()
    }

    // O volume saiu: solta o player e os descritores do arquivo que estava nele,
    // antes que o sistema encerre o processo. O C guarda o ponto e avisa.
    @JvmStatic fun volumeSaiu(raiz: String) {
        val solta = Runnable {
            val caminho = if (arquivoLocal(urlAtual)) Uri.parse(urlAtual).path else null
            if (caminho != null && caminho.startsWith("$raiz/")) {
                pedidos.incrementAndGet()
                liberar()
                urlAtual = ""
            }
        }
        if (Looper.myLooper() == Looper.getMainLooper()) solta.run() else principal.post(solta)
    }

    // .mpd no fim do path ou no fim de um valor de query param
    // (/api/live?file=canal.mpd). O valor chega decodificado e sem a query ou
    // o fragmento aninhados, entao file=canal.mpd%3Ftoken%3Dabc (MPD assinado)
    // e ate file=canal.mpd%3Fexpires%3D...T...%3A59Z (ISO 8601) tambem casam.
    // Funcao pura sobre String: o valor decodificado NAO pode ir ao
    // Uri.parse, que leria o primeiro ':' de "2026-11-20T23:59:59Z" como
    // esquema e devolveria path nulo. Nao bate em "dash" solto nem em dominio.
    internal fun isMpdUri(url: String): Boolean {
        // .mpd no fim do caminho da URL propria (sem query nem fragmento).
        // O fragmento EXTERNO sai primeiro: o Uri real devolve query nula
        // para film.mp4#t=10?file=canal%2Empd, entao so a query da propria
        // URL pode ser lida; procurar '?' antes de cortar '#' transformava
        // fragmento em query e forcava DASH num MP4 progressivo.
        val semFragmento = url.substringBefore('#')
        val caminho = semFragmento.substringBefore('?')
        if (caminho.endsWith(".mpd", true)) return true
        // .mpd no fim do valor decodificado de um param de query: corta no
        // primeiro '?' ou '#' ANINHADO (a query do valor) e testa o sufixo.
        // O '?'/'#' de corte e o que vem codificado no proprio valor
        // (canal.mpd%3Ftoken%3Dabc -> "canal.mpd?token=abc" -> "canal.mpd");
        // o separador de params da URL externa ('&' cru) sai antes, no split.
        val query = semFragmento.substringAfter('?', "")
        if (query.isEmpty()) return false
        return query.split('&').any {
            val valor = it.substringAfter('=', it)
            decodifica(valor).substringBefore('?').substringBefore('#').endsWith(".mpd", true)
        }
    }

    // Escape invalido nao pode descartar o valor inteiro: canal.mpd%3Ftoken%3D%ZZ
    // estoura no URLDecoder, mas o "%3F" valido ainda esconde a query aninhada
    // que separa o MPD da assinatura. Primeiro a decodificacao estrita; so se
    // falhar entra a variante que deixa o '%' invalido literal.
    private fun decodifica(valor: String): String = try {
        java.net.URLDecoder.decode(valor, "UTF-8")
    } catch (e: Exception) {
        val out = StringBuilder(valor.length)
        val bytes = java.io.ByteArrayOutputStream()
        fun flush() {
            if (bytes.size() > 0) { out.append(bytes.toString("UTF-8")); bytes.reset() }
        }
        var i = 0
        while (i < valor.length) {
            val c = valor[i]
            if (c == '+') { flush(); out.append(' '); i++ }
            else if (c == '%' && i + 2 < valor.length) {
                val hi = Character.digit(valor[i + 1], 16)
                val lo = Character.digit(valor[i + 2], 16)
                if (hi >= 0 && lo >= 0) { bytes.write(hi shl 4 or lo); i += 3 }
                else { flush(); out.append('%'); i++ }
            } else { flush(); out.append(c); i++ }
        }
        flush()
        out.toString()
    }

    private fun decoderDolby(nome: String): Boolean {
        val n = nome.lowercase()
        return n.contains("dolby") || Regex("""\.dv(he|h1|av|a1)""").containsMatchIn(n)
    }


    // Cold opens and prepared opens share renderers, headers, cache, decoder
    // fallback and memory policy. Only preload's audio callbacks and source
    // factory stay dormant until this same player becomes the active session.
    private fun criarPlayer(act: Activity, url: String, cabecalhos: String, preset: Int,
                            pedidoCache: Int, preparando: Boolean, geracao: Int, construir: Boolean = true,
                            idiomaAudio: String = "", titulo: String = "", kbps: Int = kbpsDeclarado,
                            partidaInicial: Boolean = false): RecursosPlayer {
        // Em aparelho de pouca RAM (ActivityManager: isLowRamDevice,
        // memoryClass <= 128 MB ou totalMem <= 3 GiB; a TCL de 2,4 GB tem
        // memoryClass 192 e so cai pelo totalMem)
        // o teto do buffer cai para a metade: gpu-cache + buffer + pedacos
        // paralelos + preparo do proximo titulo estouraram uma TV de 2,4 GB
        // (PSS ~575 MB, lmkd matou o app). Aparelho com RAM sobrando nao muda.
        val heap = Runtime.getRuntime().maxMemory()
        val am = act.getSystemService(Context.ACTIVITY_SERVICE) as? android.app.ActivityManager
        val totalMem = am?.let { a -> android.app.ActivityManager.MemoryInfo().also { a.getMemoryInfo(it) }.totalMem } ?: 0L
        val poucaRam = (am != null && (am.isLowRamDevice || am.memoryClass <= 128 ||
                        (totalMem in 1L..(3L shl 30)))).also { poucaRamAparelho = it }
        val tetoBuffer = if (poucaRam) (heap / 8).coerceIn(24L shl 20, 48L shl 20).toInt()
                         else (heap / 4).coerceIn(32L shl 20, 96L shl 20).toInt()
        // preset = MiB from Settings (0 Auto). ExoPlayer holds it in the Java heap: never past heap/3.
        // Auto with a high declared bitrate: 48 MB is ~7 s of a 52.8 Mbps remux
        // (TCL rebuffered every 12-30 s). Aim at 30 s of it, never past heap/5
        // and 80 MB on low RAM (the 575 MB PSS kill), heap/3 and 192 MB otherwise.
        val porBitrate = kbps.toLong() * 1000 / 8 * 30
        val tetoAlto = if (poucaRam) minOf(heap / 5, 80L shl 20) else minOf(heap / 3, 192L shl 20)
        val autoBytes = porBitrate.coerceAtMost(tetoAlto).coerceAtLeast(tetoBuffer.toLong()).toInt()
        val (minMs, maxMs, bytes) = if (preset > 0)
            Triple(50_000, 150_000, minOf(preset.toLong() shl 20, heap / 3).toInt())
        else Triple(50_000, 50_000, autoBytes)
        val r = RecursosPlayer(CargaPlayer(minMs, maxMs, bytes, preparando), maxMs,
            if (preparando) idiomaAudio else "", nativeStereoDownmix())
        try {
            val live = !preparando && nativeLive()
            val http = DefaultHttpDataSource.Factory().setAllowCrossProtocolRedirects(true)
                .setConnectTimeoutMs(if (live) 10000 else 15000)
                .setReadTimeoutMs(if (live) 10000 else 20000)
            val props = HashMap<String, String>()
            var ua: String? = null
            for (linha in cabecalhos.split('\n')) {
                val i = linha.indexOf(':')
                if (i <= 0) continue
                val nome = linha.substring(0, i).trim()
                val valor = linha.substring(i + 1).trim()
                if (nome.isEmpty()) continue
                if (nome.equals("User-Agent", ignoreCase = true)) { http.setUserAgent(valor); ua = valor }
                else props[nome] = valor
            }
            http.setDefaultRequestProperties(props)
            val requested = java.util.concurrent.atomic.AtomicBoolean()
            val response = java.util.concurrent.atomic.AtomicBoolean()
            // Wrap HTTP inside the connection gate: queued time is not request time,
            // and responseCode belongs to HTTP, not the LimitedDataSource wrapper.
            val liveHttp = DataSource.Factory {
                val d = http.createDataSource()
                object : DataSource by d {
                    override fun open(dataSpec: DataSpec): Long {
                        if (requested.compareAndSet(false, true)) nativeLiveRequest(geracao)
                        try {
                            val length = d.open(dataSpec)
                            if (response.compareAndSet(false, true)) {
                                val status = (d as? HttpDataSource)?.responseCode ?: 0
                                val type = d.responseHeaders.entries.firstOrNull { it.key.equals("Content-Type", true) }
                                    ?.value?.firstOrNull()?.substringBefore(';')?.takeIf { it.matches(Regex("[A-Za-z0-9.+/-]+")) } ?: "unknown"
                                Log.i(TAG, "[guia] response status=$status contentType=$type")
                            }
                            return length
                        } catch (e: java.io.IOException) {
                            val status = (e as? HttpDataSource.InvalidResponseCodeException)?.responseCode ?: 0
                            Log.i(TAG, "[guia] request failed status=$status error=${e.javaClass.simpleName}")
                            throw e
                        }
                    }
                }
            }
            val limited = !preparando && limitedNext
            // Check only once per player. HLS segments share the same connection gate.
            val checked = java.util.concurrent.atomic.AtomicBoolean()
            val serialHttp: DataSource.Factory = if (limited) LimitedDataSource.Factory(if (live) liveHttp else http, { r.carga.cancelada }) {
                if (checked.compareAndSet(false, true)) nativeLimitedStatus() else 0
            } else if (live) liveHttp else http
            val baixa = url.lowercase()
            val adaptativo = !arquivoLocal(url) && (baixa.contains(".m3u8") || baixa.contains("m3u8?") ||
                isMpdUri(url))
            val progressivo = !adaptativo && !limited && ParaleloDataSource.serve(Uri.parse(url))
            val epoca = redeLivre
            if (progressivo && !live) {
                r.destinos = ultimoDestino.daSessao(url, cabecalhos, epoca); r.redeDestinos = epoca
            }
            if (PartidaPlayer.elegivel(epoca, kbps, auto = preset == 0,
                    vod = partidaInicial && !preparando && !live && titulo.isNotEmpty(),
                    progressivo = progressivo, poucaRam = poucaRam || totalMem <= 0L, limitada = limited)) {
                r.carga.partida = PartidaPlayer(epoca, kbps, autorizar = {
                    epoca == redeLivre &&
                        try { nativePartidaPermitida(geracao) } catch (_: UnsatisfiedLinkError) { false }
                }) { rede, origem ->
                    try { nativePartidaKbps(rede, origem) } catch (_: UnsatisfiedLinkError) { 0 }
                }
            }
            // Cache off or not applicable for a VOD: whatever was kept is stale.
            if (pedidoCache <= 0 || limited) { r.cacheEstado = CacheSessao.DESLIGADO; if (titulo.isNotEmpty()) CacheMidia.descartar("setting off") }
            else if (!progressivo) {
                r.cacheEstado = CacheSessao.NAO_SE_APLICA
                if (titulo.isNotEmpty()) CacheMidia.descartar("not progressive")
            } else {
                val aoFalhar: (Boolean) -> Unit = { semEspaco ->
                    principal.post {
                        r.cacheEstado = if (semEspaco) CacheSessao.DISCO_CHEIO else CacheSessao.FALHOU
                        if (r.adotado && recursosAtuais === r && cacheEstado == CacheSessao.ATIVO) {
                            cacheEstado = r.cacheEstado
                            Log.w(TAG, "seek cache off for this session (${if (semEspaco) "ENOSPC" else "write error"})")
                            relatarCache(sessao)
                        }
                    }
                }
                // WARM RESUME: the same title and source reuse the downloaded part.
                val guardado = if (titulo.isNotEmpty())
                    CacheMidia.pegar(titulo, url.substringBefore('#'), pedidoCache, cabecalhos, aoFalhar) else null
                // Mesmo um prefixo parcial em disco pode parecer 1,5 s de
                // rede rápida quando finalmente chega a resposta da lacuna.
                if (guardado != null) r.carga.partida?.encerrar()
                val (c, estado) = if (guardado != null) guardado to CacheSessao.ATIVO
                                  else CacheMidia.criar(act.cacheDir, pedidoCache, aoFalhar)
                r.cache = c; r.cacheEstado = estado
            }
            val fraca = progressivo && !preparando &&
                try { nativeRedeFraca(url.substringBefore('#')) } catch (_: UnsatisfiedLinkError) { false }
            r.rede = { token ->
                val rede: DataSource.Factory = if (limited || live) serialHttp
                    else ParaleloDataSource.Factory(ua, props, http, medidor, token, r.semRange,
                        canEase = { token == medidorToken && thumbnailHeadroom(20_000L) == ThumbnailHeadroom.READY &&
                            thumbnailBufferStable && thumbnailBufferMs >= 20_000L },
                        onOrigin = { origem ->
                            if (token == medidorToken)
                                r.carga.partida?.resposta(origem, SystemClock.elapsedRealtime())
                        }, destinos = r.destinos, umaConexao = fraca)
                r.cache?.fabrica(rede) ?: rede
            }
            val origemPreparo = if (preparando) {
                val origem = HttpPreparo(serialHttp, MediaHttpBudget::tryAcquirePreload, {
                    synchronized(travaPreparo) {
                        val s = preparo
                        if (s != null && s.recursos === r && preparoAtual(s)) {
                            Log.i(TAG, "[preparo] cancelado motivo=conexoes")
                            cancelarPreparo(s.token)
                        }
                    }
                }, doisLeitores = construir, // o Próximo coexiste com o vídeo atual
                    destinos = r.destinos)
                r.httpPreparo = origem
                r.cache?.fabrica(origem) ?: origem
            } else serialHttp
            val token = if (preparando) 0L else medidor.sessao(geracao).also { medidorToken = it }
            val network = if (preparando) origemPreparo else r.rede(token)
            r.origem = OrigemPlayer(network, r.carga, progressivo)
            val reserva = if (nativeAudioSyncDisponivel()) ReservaAudio(act) else null
            r.reserva = reserva
            // Prefer FFmpeg only on the single retry after an audio decoder failure.
            // F06 tap is at the sink input; F07 gain stays in its processors.
            r.renderizadores = object : androidx.media3.exoplayer.DefaultRenderersFactory(act) {
                override fun buildVideoRenderers(
                    context: Context,
                    extensionRendererMode: Int,
                    mediaCodecSelector: androidx.media3.exoplayer.mediacodec.MediaCodecSelector,
                    enableDecoderFallback: Boolean,
                    eventHandler: Handler,
                    eventListener: androidx.media3.exoplayer.video.VideoRendererEventListener,
                    allowedVideoJoiningTimeMs: Long,
                    out: java.util.ArrayList<Renderer>
                ) {
                    super.buildVideoRenderers(context, extensionRendererMode, mediaCodecSelector,
                        enableDecoderFallback, eventHandler, eventListener, allowedVideoJoiningTimeMs, out)
                    val renderer = Hdr10PlusVideoRenderer(
                        androidx.media3.exoplayer.video.MediaCodecVideoRenderer.Builder(context)
                            .setCodecAdapterFactory(codecAdapterFactory)
                            .setMediaCodecSelector(mediaCodecSelector)
                            .setAllowedJoiningTimeMs(allowedVideoJoiningTimeMs)
                            .setEnableDecoderFallback(enableDecoderFallback)
                            .setEventHandler(eventHandler)
                            .setEventListener(eventListener)
                            .setMaxDroppedFramesToNotify(
                                androidx.media3.exoplayer.DefaultRenderersFactory.MAX_DROPPED_VIDEO_FRAME_COUNT_TO_NOTIFY),
                        { nativeHdr10pStrip() })
                    for (i in out.indices) {
                        if (out[i] is androidx.media3.exoplayer.video.MediaCodecVideoRenderer) {
                            out[i] = renderer
                            return
                        }
                    }
                    out.add(0, renderer)
                }

                override fun buildAudioSink(context: Context, enableFloatOutput: Boolean,
                                            enableAudioTrackPlaybackParams: Boolean): AudioSink {
                    // Sonic needs integer PCM; float output bypasses audio processors.
                    val construtor = DefaultAudioSink.Builder(context).setEnableFloatOutput(false)
                        .setEnableAudioTrackPlaybackParams(false)
                        .setAudioProcessors(if (r.stereoDownmix)
                            arrayOf(r.noite, stereoDownmixProcessor(), r.proc)
                        else arrayOf(r.noite, r.proc))
                    if (BuildConfig.NUVIO_AUDIO_DELAY_EXPERIMENT)
                        construtor.setAudioTrackProvider(SaidaSom.provedor { r.trilha = java.lang.ref.WeakReference(it) })
                    val sink = construtor.build()
                    return SaidaAudioSink(reserva?.controlador?.wrapAudioSink(sink) ?: sink, r.tap,
                        { r.velocidadePcm || r.stereoDownmix }, { r.adotado })
                }
            }.setExtensionRendererMode(if (!preparando && preferirFfmpegAudio)
                androidx.media3.exoplayer.DefaultRenderersFactory.EXTENSION_RENDERER_MODE_PREFER
                else androidx.media3.exoplayer.DefaultRenderersFactory.EXTENSION_RENDERER_MODE_ON)
                .setEnableDecoderFallback(true)
            val extratores = ExtratoresSemRange(r.semRange)
            r.fabricaMidia = DefaultMediaSourceFactory(act, reserva?.controlador?.wrap(extratores) ?: extratores)
                // ParaleloDataSource faz as tres tentativas de transporte;
                // nao empilhar outra rodada invisivel do Loader antes da
                // maquina de reconexao 3/10/25 s do nucleo.
                .setLoadErrorHandlingPolicy(PoliticaErroParalelo(ParaleloDataSource.previa(Uri.parse(url))))
                .setDataSourceFactory(if (arquivoLocal(url)) FonteSemCaminho(DefaultDataSource.Factory(act, r.origem))
                else if (limited) DefaultDataSource.Factory(act, r.origem) else LivePlaylistDataSource.Factory(
                    DefaultDataSource.Factory(act, r.origem),
                    DefaultHttpDataSource.Factory().setAllowCrossProtocolRedirects(true)
                        .setConnectTimeoutMs(2000).setReadTimeoutMs(2000)
                        .setUserAgent(ua).setDefaultRequestProperties(props.filterKeys {
                            !it.equals("If-None-Match", true) && !it.equals("If-Modified-Since", true)
                        }),
                    report = { Log.i(TAG, it) },
                    liveTsUri = Uri.parse(url).takeIf { live && LivePlaylistDataSource.isLiveTs(it) },
                ))
            reserva?.controlador?.apply {
                onSourceChanged(url)
                if (!arquivoLocal(url)) setSpotSource(url, url, http, DefaultExtractorsFactory(),
                    localEngine = live || limited || adaptativo || urlLocal(url))
            }
            if (construir) construirPlayer(act, r)
            Log.i(TAG, "[player] buffer preset=$preset min=${minMs / 1000}s max=${maxMs / 1000}s teto=${bytes shr 20}MB preparo=$preparando")
            return r
        } catch (e: Exception) {
            soltarRecursosPreparo(r)
            throw e
        }
    }

    private fun construirPlayer(act: Activity, r: RecursosPlayer) {
        val builder = ExoPlayer.Builder(act, r.renderizadores).setLoadControl(r.carga).setMediaSourceFactory(r.fabricaMidia)
            // Renderer teardown runs on Media3's playback thread. Bound UI waits.
            .setReleaseTimeoutMs(200)
            .setDetachSurfaceTimeoutMs(200)
        val seletor = if (r.idiomaAudio.isNotEmpty()) SeletorAudioPreparo(act, r.idiomaAudio, r.escolha)
                      else SeletorPar(act, r.escolha)
        r.seletor = seletor
        seletor.parameters = seletor.parameters.buildUpon()
            .setTunnelingEnabled(nativeTunneling() && !r.stereoDownmix).build()
        builder.setTrackSelector(seletor)
        r.fioPreparo?.let { builder.setPlaybackLooper(it.looper) }
        r.bandaPreparo?.let { builder.setBandwidthMeter(it) }
        r.p = builder.build()
        // Um unico ouvinte acompanha o AudioTrack desde o preparo ate a
        // reproducao, inclusive durante a troca dos ouvintes na adocao.
        r.saidaAtraso?.let { saida ->
            r.p.addAnalyticsListener(object : AnalyticsListener {
                override fun onAudioTrackInitialized(eventTime: AnalyticsListener.EventTime, audioTrackConfig: AudioSink.AudioTrackConfig) {
                    saida.iniciar(audioTrackConfig)
                }

                override fun onAudioTrackReleased(eventTime: AnalyticsListener.EventTime, audioTrackConfig: AudioSink.AudioTrackConfig) {
                    saida.liberar()
                }
            })
        }
        if (liberacoesEmCurso.get() > 0) {
            try { r.p.audioSessionId = androidx.media3.common.util.Util.generateAudioSessionIdV21(act) }
            catch (e: Exception) { Log.w(TAG, "sessao de audio nova: $e") }
        }
        // Sem foco de audio: o volume da soundbar/HDMI nao pode pausar (#581).
        r.p.setAudioAttributes(AudioAttributes.Builder().setUsage(C.USAGE_MEDIA)
            .setContentType(C.AUDIO_CONTENT_TYPE_MOVIE).build(), false)
        r.p.trackSelectionParameters = r.p.trackSelectionParameters.buildUpon()
            .setTrackTypeDisabled(C.TRACK_TYPE_TEXT, true).build()
    }

    private fun abrirMain(url: String, cabecalhos: String, reabrindo: Boolean,
                          inicioMs: Int, geracao: Int, pedido: Int, fracao: Int = 0, esperaInicio: Long = -1L,
                          preparada: Preparo? = null, pausado: Boolean = false) {
        if (pedido != pedidos.get()) {
            preparada?.recursos?.let { soltarRecursosPreparo(it) }
            return
        }
        val act = activity
        if (act == null) {
            preparada?.recursos?.let { soltarRecursosPreparo(it) }
            confirmarRetomada(geracao, false)
            return
        }
        val espera = if (esperaInicio < 0) SystemClock.elapsedRealtime() else esperaInicio
        if (esperaInicio < 0) {
            // A reopen of this same session (decoder fallback) keeps the other file's audio.
            doadorDaAbertura = if (reabrindo) doadorPendente ?: doadorPedido else doadorProximo
            if (!reabrindo) doadorProximo = null
            liberar()
            // O C envia ganho/pausa depois de abrir; a espera nao pode apaga-los.
            ganhoPct = 100
            volumePct = 100
            if (!reabrindo) pausaPedida = pausado
        }
        // MStar/Amlogic: o overlay e o decoder antigos precisam sair antes do novo.
        // Poll no Handler deixa Back/parar funcionar enquanto o release corre em fundo.
        if (limitedNext || limitedSession || preparada?.proximo == true || (semRecriar && preparada == null)) {
            val ms = SystemClock.elapsedRealtime() - espera
            if (liberacoesEmCurso.get() > 0 && (limitedNext || limitedSession || ms < 3000)) {
                principal.postDelayed({
                    abrirMain(url, cabecalhos, reabrindo, inicioMs, geracao, pedido, fracao, espera, preparada, pausado)
                }, 25)
                return
            }
            Log.i(TAG, "[player] esperou o release anterior $ms ms (pendentes=${liberacoesEmCurso.get()})")
        }
        // A rota ou o orçamento de conexões podem mudar durante o release.
        val recusa = when {
            preparada == null -> null
            preparada.rede != redeLivre -> "rede"
            preparada.recursos?.httpPreparo?.adotar() == false -> "conexoes"
            else -> null
        }
        if (preparada != null && recusa != null) {
            Log.i(TAG, "[preparo] recusado motivo=$recusa")
            preparada.recursos?.let { soltarRecursosPreparo(it) }
            abrirMain(url, cabecalhos, reabrindo, inicioMs, geracao, pedido, fracao, espera, pausado = pausado)
            return
        }
        limitedSession = limitedNext
        novaSuperficie(act)
        mostrarQuadro(url, tituloPedido, cabecalhos)
        pedidoAtivo = pedido
        hdrRecriadoPara = ""; quadroVisto = false
        recriando = false; recriaAgendada = false; recuperouSuperficie = false; estavelEmitido = false
        principal.removeCallbacks(recriar)
        principal.removeCallbacks(estavelRun)
        val minha = sessao
        urlAtual = url
        cabAtual = cabecalhos
        inicioAtualMs = inicioMs
        geracaoNative = geracao
        fracaoAtual = if (inicioMs > 0) 0 else fracao
        fracaoPendente = 0
        retomadaSemRangeAvisada = false
        abriuEm = SystemClock.elapsedRealtime()
        if (!reabrindo) { retentou = false; preferirFfmpegAudio = false }
        try {
            ParaleloDataSource.Estat.zerar()
            quadrosPerdidos = 0L; statsTiques = 0
            val titulo = tituloPedido
            tituloAberto = ""
            afrTitulo = titulo
            val r = preparada?.recursos ?: criarPlayer(act, url, cabecalhos, bufferPreset, cacheMbPedido, false,
                geracao, titulo = titulo, partidaInicial = !reabrindo && !pausaPedida &&
                    doadorDaAbertura == null && inicioMs == 0 && fracao == 0)
            r.sessaoAdotada = minha
            if (preparada != null) {
                // O teto em bytes pode ser atingido antes de 2,5 s. Registrar
                // apenas a duração observada no ponto que o Play vai aproveitar.
                val bufferMs = when {
                    preparada.fracaoPendente > 0 || (inicioMs > 0 && !preparada.inicioAceito) -> -1L
                    preparada.proximo -> preparada.bufferFonteMs
                    else -> r.p.totalBufferedDuration
                }
                val tipo = if (preparada.proximo) "proximo" else "ficha"
                val motivo = when {
                    bufferMs >= 2_500 -> "duracao"
                    r.carga.cheio() -> "teto"
                    else -> "parcial"
                }
                medidorToken = medidor.sessao(geracao)
                val fichaAtiva = !preparada.proximo && !pausaPedida && !limitedSession
                r.origem.primeiraLeituraFicha = fichaAtiva && bufferMs == 0L && r.p.playbackState != Player.STATE_READY
                r.origem.continuarFicha = fichaAtiva && bufferMs > 0 && r.p.playbackState == Player.STATE_READY
                r.promover(medidorToken)
                if (!r.construido()) construirPlayer(act, r)
                Log.i(TAG, "[preparo] adotado tipo=$tipo motivo=$motivo buffer_ms=$bufferMs")
            }
            val p = r.p
            recursosAtuais = r
            player = p
            thumbnailSourceOpen = true
            thumbnailSourceEpoch++
            thumbnailHeadroomSample = null
            thumbnailBufferStable = false
            thumbnailBufferHealth.sample(SystemClock.elapsedRealtime(), 0, false)
            thumbnailPlayWhenReady = true
            thumbnailLoading = true

            processador = r.proc
            r.tap.ligado = tap.ligado
            tap = r.tap
            cacheMidia = r.cache; cacheEstado = r.cacheEstado
            if (preparada == null && r.cache != null) { tituloAberto = titulo; chaveAberta = url.substringBefore('#') }
            bufferAlvoMs = r.alvoMs; bufferMinMs = r.carga.minMs; bufferBytes = r.carga.bytes
            if (preparada != null) {
                decoderDv = preparada.decoderDv
                p.setAudioAttributes(AudioAttributes.Builder().setUsage(C.USAGE_MEDIA)
                    .setContentType(C.AUDIO_CONTENT_TYPE_MOVIE).build(), false)
                try { nativeAudioEstado(r.audioFormato) } catch (_: UnsatisfiedLinkError) {}
            }
            r.saidaAtraso?.adotar { config ->
                if (atual(minha)) {
                    try {
                        if (config == null) {
                            // Suspende o ajuste sem apagar o pedido do titulo.
                            nativeAudioSaidaModo(minha, false, false, false)
                        } else {
                            nativeAudioSaidaModo(minha, config.pcm, config.offload, config.tunneling)
                        }
                    } catch (_: UnsatisfiedLinkError) {}
                }
            }
            aplicarGanho()
            relatarCache(minha)
            val ouv = ouvinte(minha); val ana = analitico(minha)
            ouvinteAtual = ouv; analiticoAtual = ana
            p.addListener(ouv)
            p.addAnalyticsListener(ana)
            p.setVideoFrameMetadataListener { ptsUs, _, _, _ ->
                val audit = seekAudit.get()
                if (audit != null && audit.session == minha) {
                    val elapsed = SystemClock.elapsedRealtime() - audit.sinceMs
                    val frame = audit.frames.getAndIncrement()
                    if (frame < 16 && elapsed <= 10000) {
                        Log.i(TAG, "[seek-audit] output id=${audit.id} frame=$frame ptsMs=${ptsUs / 1000} targetMs=${audit.targetMs} deltaMs=${ptsUs / 1000 - audit.targetMs} elapsedMs=$elapsed")
                    }
                    if (frame >= 15 || elapsed > 10000) seekAudit.compareAndSet(audit, null)
                }
            }

            val sv = superficie
            if (sv != null) {
                sv.visibility = View.VISIBLE
                p.setVideoSurfaceView(sv)
                sv.holder.addCallback(depoisDoMedia3)
            }
            // A guide window may arrive while this open waits for decoder release.
            // liberar() cleared the previous session; calculate the new request now.
            if (temJanela) calcularJanela() else aplicarEncaixe()
            relatarPreviewAudio()

            if (preparada == null) {
                val mediaItem = itemMidia(url)
                val par = doadorDaAbertura?.let { montarPar(act, r, url, it, inicioMs.toLong()) }
                doadorDaAbertura = null
                fun definir(ms: Long) { if (par != null) p.setMediaSource(par, ms) else p.setMediaItem(mediaItem, ms) }
                var inicioAceito = false
                if (inicioMs > 0) {
                    try {
                        // Set position before prepare; no redundant initial Range.
                        definir(inicioMs.toLong())
                        inicioAceito = true
                    } catch (e: Exception) {
                        Log.w(TAG, "posicao inicial recusada; usando retomada normal: " +
                            if (arquivoLocal(url)) e.javaClass.simpleName else "$e")
                        definir(C.TIME_UNSET)
                    }
                } else definir(C.TIME_UNSET)
                if (inicioMs <= 0 && fracaoAtual > 0) fracaoPendente = fracaoAtual
                else confirmarRetomada(geracao, inicioAceito)
                p.playWhenReady = !pausaPedida
                // false -> false nao gera callback quando a pausa chegou sem player.
                if (pausaPedida) ev(EV_PAUSADO)
                p.prepare()
            } else if (preparada.proximo) {
                // The next-episode source owns the warmed sample queues. Its
                // new player prepares that existing source at the exact same
                // period position, after the previous decoder has been released.
                fracaoPendente = preparada.fracaoPendente
                p.setMediaSource(r.fontePrecarregada!!, preparada.posicaoFonteMs)
                if (fracaoPendente <= 0) confirmarRetomada(geracao, inicioMs > 0 || preparada.inicioAceito)
                p.playWhenReady = !pausaPedida
                if (pausaPedida) ev(EV_PAUSADO)
                p.prepare()
            } else {
                // Transfer timeline/resume state before publishing READY. No new
                // media item, prepare or initial request on this adoption path.
                fracaoPendente = preparada.fracaoPendente
                if (fracaoPendente > 0) aplicarFracao(p)
                else confirmarRetomada(geracao, preparada.inicioAceito)
                ouv.onTracksChanged(p.currentTracks)
                ouv.onVideoSizeChanged(p.videoSize)
                ouv.onPlaybackStateChanged(p.playbackState)
                p.playWhenReady = !pausaPedida
                if (pausaPedida) ev(EV_PAUSADO)
            }
            principal.postDelayed(tique(minha), TIQUE_MS)
        } catch (e: Exception) {
            preparada?.recursos?.let { if (recursosAtuais !== it) soltarRecursosPreparo(it) }
            confirmarRetomada(geracao, false)
            Log.w(TAG, "abrir: " + if (arquivoLocal(url)) e.javaClass.simpleName else "$e")
            evErro(geracao, -1, 0)
        }
    }

    // Sobe a sessao e solta tudo; qualquer callback pendente do player velho
    // morre na conferencia do numero.
    private fun liberar(adiar: Boolean = false) {
        soltarAdiado()
        AudioFeedDiagnostics.report(force=true)
        recuperacaoLive?.cancel()
        recuperacaoLive = null
        sessao++
        if (BuildConfig.NUVIO_AUDIO_DELAY_EXPERIMENT) {
            try { nativeAudioSaidaReset(sessao) } catch (_: UnsatisfiedLinkError) {}
        }
        medidor.encerrar()
        val recursos = recursosAtuais
        recursos?.adotado = false
        recursos?.carga?.cancelada = true
        recursos?.liberado = true
        recursos?.reserva?.liberar()
        recursos?.reserva = null
        recursosAtuais = null
        val p = player
        player = null
        thumbnailSourceOpen = false
        thumbnailHeadroomSample = null
        thumbnailPlayWhenReady = false
        thumbnailLoading = false
        pronto = false
        seekAudit.set(null)
        miniaturaTocou = false; miniaturaTocando = false
        duracaoEnviada = -1
        videoW = 0; videoH = 0
        temJanela = false
        assinatura = ""
        audios = ArrayList(); legendas = ArrayList()
        audioEscolhido = -1; legendaEscolhida = -1
        esquecerDoador()
        decoderDv = false
        ultHdr = ""; ultDv = -1; ultAtmos = -1
        avisouSemAudio = false
        val sv = superficie
        val ouv = ouvinteAtual; val ana = analiticoAtual
        ouvinteAtual = null; analiticoAtual = null
        soltando = null
        if (p != null) {
            // Remove listeners before posting stop/release to the application looper.
            try { if (ouv != null) p.removeListener(ouv) } catch (e: Exception) { }
            try { if (ana != null) p.removeAnalyticsListener(ana) } catch (e: Exception) { }
            // A superficie velha fica com o player velho; a proxima abertura cria outra.
            superficie = null
            val soltar = Runnable {
                // Esconde sem destruir a superficie (destruir acorda o callback do Media3).
                try { sv?.layoutParams = FrameLayout.LayoutParams(1, 1) } catch (e: Exception) { }
                liberarEmFundo(p, sv) { recursos?.let { liberarFontePreparo(it) } }
            }
            if (adiar) {
                // O fim do decoder segura a GPU por um quadro inteiro (190-207 ms
                // na TCL, 23/12), bem no comeco da animacao de quem fechou o
                // trailer (o menu abrindo). O som para ja, a tela ja cobre o
                // video, e o player so e solto depois da animacao. Qualquer
                // abertura nova solta antes (soltarAdiado).
                try { p.playWhenReady = false } catch (e: Exception) { Log.w(TAG, "pausa do adiado: $e") }
                adiado = soltar
                adiadoEm = SystemClock.elapsedRealtime()
                principal.postDelayed(soltarNoPrazo, ADIA_SOLTAR_MS)
            } else soltar.run()
        }
        // F07: the session cache goes with its player (released and deleted
        // off the main thread, after the canceled loaders unwind).
        // WARM RESUME: a healthy cache of a known title is kept for the next open.
        cacheMidia?.let {
            if (mornoLigado && tituloAberto.isNotEmpty()) CacheMidia.guardar(it, tituloAberto, chaveAberta, cabAtual)
            else it.liberar()
        }
        cacheMidia = null
        tituloAberto = ""
        cacheEstado = CacheSessao.DESLIGADO
        cacheTiques = 0
        processador = null
        // Depois do release (o fio de reproducao ja parou): sem audio decodificado.
        tap.encerrar()
        try { nativeAudioEstado(AudioSyncTap.FMT_NENHUM) } catch (_: UnsatisfiedLinkError) {}
        superficie?.visibility = View.GONE
        afrTitulo = ""
        afrRestaurar()
    }

    private fun novaSuperficie(act: Activity) {
        if (superficie != null) return
        val c = camada ?: return
        val sv = SurfaceView(act)
        sv.visibility = View.GONE
        // A superficie de video nunca pega o foco do controle: as teclas chegam
        // ao app pelo foco da SDLSurface (SDLSurface.onKey), e foco em outra
        // View deixa o processo vivo e a tela sem resposta (#318).
        sv.isFocusable = false
        sv.isFocusableInTouchMode = false
        sv.holder.addCallback(antesDoMedia3)
        observarJanela(sv)
        c.addView(sv, FrameLayout.LayoutParams(FrameLayout.LayoutParams.MATCH_PARENT, FrameLayout.LayoutParams.MATCH_PARENT))
        superficie = sv
    }

    // QUANTO O MEDIA3 SEGUROU O FIO PRINCIPAL ao perder a superficie (recriar,
    // ou o sistema ao esconder o app: tecla de ajustes da TV, Home). O callback
    // dele entra na lista entre estes dois (setVideoSurfaceView, em abrirMain).
    private var destruirIni = 0L
    private val antesDoMedia3 = object : SurfaceHolder.Callback {
        override fun surfaceCreated(h: SurfaceHolder) {
            superficie?.let { if (h === it.holder) recuperarJanela(it) }
            Log.i(TAG, "[dvtrace] created sessao=$sessao holder=${System.identityHashCode(h)} atual=${h === superficie?.holder} hdr=$ultHdr frame=${h.surfaceFrame}")
        }
        override fun surfaceChanged(h: SurfaceHolder, f: Int, w: Int, a: Int) {
            superficie?.let { if (h === it.holder) recuperarJanela(it) }
            Log.i(TAG, "[dvtrace] changed sessao=$sessao holder=${System.identityHashCode(h)} atual=${h === superficie?.holder} tamanho=${w}x$a formato=$f hdr=$ultHdr")
        }
        override fun surfaceDestroyed(h: SurfaceHolder) {
            superficie?.let { if (h === it.holder) recuperarJanela(it) }
            destruirIni = SystemClock.elapsedRealtime()
            Log.i(TAG, "[dvtrace] destroyed sessao=$sessao holder=${System.identityHashCode(h)} atual=${h === superficie?.holder} hdr=$ultHdr")
        }
    }
    private val depoisDoMedia3 = object : SurfaceHolder.Callback {
        override fun surfaceCreated(h: SurfaceHolder) {}
        override fun surfaceChanged(h: SurfaceHolder, f: Int, w: Int, a: Int) {}
        override fun surfaceDestroyed(h: SurfaceHolder) {
            Log.i(TAG, "[player] superficie destruida: Media3 segurou o fio principal por ${SystemClock.elapsedRealtime() - destruirIni} ms")
        }
    }

    // Espera o controle PARAR, nao um prazo fixo: quem passa os destaques um a
    // um cairia com a tela presa no meio do movimento seguinte. O teto evita
    // segurar o decoder enquanto alguem percorre uma fileira longa.
    private const val ADIA_SOLTAR_MS = 600L
    private const val ADIA_SOLTAR_TETO_MS = 6000L
    @Volatile @JvmField var ultimaTecla = 0L
    private var adiado: Runnable? = null
    private var adiadoEm = 0L
    private val soltarNoPrazo: Runnable = object : Runnable {
        override fun run() {
            if (adiado == null) return
            val agora = SystemClock.elapsedRealtime()
            val falta = ADIA_SOLTAR_MS - (agora - ultimaTecla)
            if (falta > 0 && agora - adiadoEm < ADIA_SOLTAR_TETO_MS) principal.postDelayed(this, falta)
            else soltarAdiado()
        }
    }
    private fun soltarAdiado() {
        val r = adiado ?: return
        adiado = null
        principal.removeCallbacks(soltarNoPrazo)
        r.run()
    }

    // Media3 requires both calls on its application looper. Heavy renderer
    // teardown stays on its playback thread; release waits at most 200 ms.
    private fun liberarEmFundo(p: ExoPlayer, sv: SurfaceView?, depois: () -> Unit = {}) {
        liberacoesEmCurso.incrementAndGet()
        val corpo = Runnable {
            val ini = SystemClock.elapsedRealtime()
            try { p.stop() } catch (e: Exception) { Log.w(TAG, "stop: $e") }
            try { p.release() } catch (e: Exception) { Log.w(TAG, "release: $e") }
            try { depois() } catch (e: Exception) { Log.w(TAG, "release preload source: $e") }
            val ms = SystemClock.elapsedRealtime() - ini
            if (ms > 5000) Log.w(TAG, "[player] release anterior levou $ms ms (>5 s: HAL de audio preso?)")
            else Log.i(TAG, "[player] release anterior levou $ms ms")
            liberacoesEmCurso.decrementAndGet()
            principal.post {
                if (sv != null && sv !== superficie) (sv.parent as? FrameLayout)?.removeView(sv)
            }
        }
        Handler(p.applicationLooper).post(corpo)
    }

    // Tique de 250 ms: a posicao que o C le sem esperar ninguem.
    private fun tique(minha: Int): Runnable = object : Runnable {
        override fun run() {
            if (!atual(minha)) return
            val p = player ?: return
            // Keep the signed live-window clock for stall detection. Only the
            // native UI position is clamped; a moving negative position is valid.
            try { nativePos(p.currentPosition, p.bufferedPosition, p.isCurrentMediaItemLive,
                recursosAtuais?.carga?.allocator?.totalBytesAllocated ?: -1, geracaoNative)
            } catch (e: UnsatisfiedLinkError) { }
            avaliarDoador(p)
            vigiarDoador(p)
            recursosAtuais?.reserva?.tique(p.currentPosition, p.duration.takeIf { it != C.TIME_UNSET } ?: 0L)
            thumbnailBufferMs = (p.bufferedPosition - p.currentPosition).coerceAtLeast(0)
            thumbnailAllocatedBytes = recursosAtuais?.carga?.allocator?.totalBytesAllocated?.toLong() ?: -1L
            thumbnailTargetBytes = recursosAtuais?.carga?.bytes?.toLong() ?: -1L
            val oldHealthReason=thumbnailBufferHealth.reason
            thumbnailBufferStable = thumbnailBufferHealth.sample(SystemClock.elapsedRealtime(), thumbnailBufferMs, p.isPlaying)
            if(AudioFeedDiagnostics.enabled && oldHealthReason!=thumbnailBufferHealth.reason)
                Log.i("AudioFeedTrace","bufferHealth stable=$thumbnailBufferStable reason=${thumbnailBufferHealth.reason} bufferMs=$thumbnailBufferMs referenceMs=${thumbnailBufferHealth.referenceBufferMs} windowMs=${thumbnailBufferHealth.windowMs} sampleGapMs=${thumbnailBufferHealth.sampleGapMs}")
            AudioFeedDiagnostics.report()
            thumbnailState = p.playbackState
            thumbnailPlaying = p.isPlaying
            thumbnailPlayWhenReady = p.playWhenReady
            thumbnailLoading = p.isLoading
            thumbnailHealthAtMs = android.os.SystemClock.elapsedRealtime()
            thumbnailHeadroomSample = ThumbnailHeadroom.Snapshot(thumbnailHealthAtMs, thumbnailSourceEpoch,
                thumbnailState, thumbnailPlaying, thumbnailPlayWhenReady, thumbnailBufferMs,
                thumbnailAllocatedBytes, thumbnailTargetBytes, thumbnailBufferStable)
            if (BuildConfig.NUVIO_AUDIO_DELAY_EXPERIMENT) SaidaSom.rota(recursosAtuais?.trilha?.get())?.let {
                try { nativeAudioSaidaRota(it) } catch (_: UnsatisfiedLinkError) {}
            }
            if (++statsTiques >= 4) { statsTiques = 0; relatarStats(p) }
            if (cacheMidia != null && cacheEstado == CacheSessao.ATIVO && ++cacheTiques >= CACHE_RELATO_TIQUES) {
                cacheTiques = 0
                relatarCache(minha)
            }
            principal.postDelayed(this, TIQUE_MS)
        }
    }

    // Uma vez por segundo, do fio principal: leituras baratas, nada alocado
    // alem da string do host (que o JNI copia).
    private fun relatarStats(p: ExoPlayer) {
        val e = ParaleloDataSource.Estat
        val buf = (p.bufferedPosition - p.currentPosition).coerceIn(0L, Int.MAX_VALUE.toLong()).toInt()
        var quadros = -1L
        var perdidos = -1L
        p.videoDecoderCounters?.let { c ->
            c.ensureUpdated()
            quadros = (c.renderedOutputBufferCount + c.droppedBufferCount).toLong()
            perdidos = quadrosPerdidos
        }
        try {
            val video = p.videoFormat
            nativeInfo(video?.sampleMimeType ?: "", video?.containerMimeType ?: "",
                video?.frameRate ?: 0f, (video?.bitrate ?: 0).coerceAtLeast(0) / 1000)
            nativeStats(if (e.usado) e.bytes.get() else -1L, buf,
                bufferAlvoMs,
                if (e.usado) MediaHttpBudget.active() else -1,
                if (e.usado) e.poolConexoes else -1,
                e.primeiroByteMs, perdidos, quadros, e.host,
                bufferMinMs, bufferBytes shr 20, if (p.isLoading) 1 else 0)
        } catch (t: UnsatisfiedLinkError) { }
    }

    // --- janela ---------------------------------------------------------------

    // Retangulo em coordenadas de layout 1920x1080; aceita origem NEGATIVA e
    // tamanho maior que a tela (zoom): a camada recorta o excedente.
    // `encaixa`: janela LISA do nucleo â€” o quadro encaixa no retangulo com
    // tarja, como o plano da LG e o LetterBox da Samsung. Sem isso o trailer
    // em "Original" (Apple 2,4:1) saia esticado em 16:9. Recorte (encaixa =
    // false) ja vem com a proporcao certa e e aplicado exato.
    private var pedX = 0; private var pedY = 0; private var pedW = 0; private var pedH = 0
    private var pedEncaixa = true

    private fun definirJanela(x: Int, y: Int, w: Int, h: Int, encaixa: Boolean) {
        pedX = x; pedY = y; pedW = w; pedH = h; pedEncaixa = encaixa
        temJanela = true
        if (player == null) return // Keep the request until the pending open attaches its surface.
        calcularJanela()
        Log.i(TAG, "[dvtrace] janela sessao=$sessao holder=${System.identityHashCode(superficie?.holder)} pedido=$x,$y ${w}x$h encaixa=$encaixa calculada=$jx,$jy ${jw}x$jh hdr=$ultHdr semRecriar=$semRecriar")
    }

    private fun calcularJanela() {
        if (pedEncaixa && videoW > 0 && videoH > 0 && pedW > 0 && pedH > 0) {
            val esc = minOf(pedW.toFloat() / videoW, pedH.toFloat() / videoH)
            jw = (videoW * esc + 0.5f).toInt()
            jh = (videoH * esc + 0.5f).toInt()
            jx = pedX + (pedW - jw) / 2
            jy = pedY + (pedH - jh) / 2
        } else {
            jx = pedX; jy = pedY; jw = pedW; jh = pedH
        }
        aplicarJanela()
    }

    // NvExtra (multiview) converte as coordenadas de layout 1920x1080 com a
    // mesma regra do player principal.
    fun larguraLogicaPublica(): Float = larguraLogica()
    fun alturaLogicaPublica(): Float = alturaLogica()

    private fun larguraLogica(): Float {
        val c = camada
        return if (interfaceMobile && c != null && c.width > 0 && c.height > 0)
            TELA_H.toFloat() * c.width / minOf(c.width, c.height) else TELA_W.toFloat()
    }

    private fun alturaLogica(): Float {
        val c = camada
        return if (interfaceMobile && c != null && c.width > 0 && c.height > 0)
            TELA_H.toFloat() * c.height / minOf(c.width, c.height) else TELA_H.toFloat()
    }

    private fun reaplicarJanela() {
        if (!temJanela) aplicarEncaixe() else aplicarJanela()
    }

    // Sem janela pedida ainda: o quadro inteiro encaixado (letterbox) na tela.
    private fun aplicarEncaixe() {
        if (temJanela) return
        val largura = larguraLogica()
        val altura = alturaLogica()
        if (videoW > 0 && videoH > 0) {
            val esc = minOf(largura / videoW, altura / videoH)
            jw = (videoW * esc + 0.5f).toInt()
            jh = (videoH * esc + 0.5f).toInt()
            jx = ((largura - jw) / 2).toInt()
            jy = ((altura - jh) / 2).toInt()
        } else {
            jx = 0; jy = 0; jw = Math.round(largura); jh = Math.round(altura)
        }
        aplicarJanela()
    }

    private fun aplicarJanela() {
        val c = camada ?: return
        val sv = superficie ?: return
        try {
            c.setBackgroundColor(if (nativeBarrasPretas()) Color.BLACK else Color.TRANSPARENT)
        } catch (_: UnsatisfiedLinkError) { c.setBackgroundColor(Color.TRANSPARENT) }
        var cw = c.width
        var ch = c.height
        if (cw < 1 || ch < 1) {
            val m = c.resources.displayMetrics
            cw = m.widthPixels; ch = m.heightPixels
        }
        val ex = cw.toFloat() / larguraLogica()
        val ey = ch.toFloat() / alturaLogica()
        // As BORDAS arredondam e o tamanho sai da diferenca: tela cheia cai
        // exatamente em 0,0,cw,ch, sem fresta.
        val x0 = Math.round(jx * ex)
        val y0 = Math.round(jy * ey)
        val x1 = Math.round((jx + jw) * ex)
        val y1 = Math.round((jy + jh) * ey)
        val largura = maxOf(1, x1 - x0)
        val altura = maxOf(1, y1 - y0)
        val gravidade = Gravity.TOP or Gravity.START
        val antes = sv.layoutParams as? FrameLayout.LayoutParams
        // Inspect the current SurfaceView, not a cached rectangle: resize or
        // replacing the surface must still apply its actual layout. Avoid both
        // allocation and requestLayout when repeated requests change nothing.
        if (antes != null && antes.width == largura && antes.height == altura &&
            antes.leftMargin == x0 && antes.topMargin == y0 &&
            antes.rightMargin == 0 && antes.bottomMargin == 0 && antes.gravity == gravidade) return
        val lp = FrameLayout.LayoutParams(largura, altura)
        lp.gravity = gravidade
        lp.leftMargin = x0
        lp.topMargin = y0
        // A superficie que ainda nao existe nasce com este layout: nao ha plano
        // preso na geometria de antes, entao nao ha o que recriar.
        val nasce = !quadroVisto && sv.holder.surface?.isValid != true
        sv.layoutParams = lp
        if (nasce) return
        // A TCL PRENDE A GEOMETRIA DO PLANO DE VIDEO: aplica o primeiro tamanho
        // e posicao da superficie e ignora as mudancas seguintes (o dono: "entra
        // recortado e nao sai; entra no esticar e fica esticado"). Recriar a
        // Surface (GONE -> VISIBLE) faz o compositor montar camada nova com a
        // geometria nova; o ExoPlayer troca a saida do decoder sem recarregar.
        //
        // SO EM SDR ATE A SUPERFICIE ESTAR ESTAVEL. No HDR/DV cada recriacao
        // aqui obrigava o Media3 a soltar a saida do decoder e o C2MtkVdecTv a
        // religar o DispLink: o aspecto salvo aplicado apos o primeiro quadro,
        // e cada troca manual de modo, mudava o tamanho e recriava (~12 vezes
        // em 30 s; TCL 2160p DV, 11/10), com o fio principal parado no glClear
        // ("renderer soltou em 7057 ms", pior quadro 6612.7 ms). Antes de
        // estavel a recriacao fica so nas TRANSICOES DE MODO (hdrNaSuperficie);
        // DEPOIS dela, uma recriacao por mudanca com a espera longa, senao o
        // plano da TCL fica preso na geometria de abertura e a troca Crop ->
        // Ajuste nao aparece (revisao 14/10). DV nativo dispensa a recriacao
        // da ABERTURA (ver recriarSuperficie); depois de estavel, a troca de
        // modo e um pedido do dono e o veto nao se aplica â€” o plano da TCL so
        // acompanha a geometria nova com a camada nascendo de novo.
        if (ultHdr.isEmpty() || ultHdr == "none") recriarSuperficie(RECRIA_ESPERA_MS)
        else if (estavelEmitido) recriarSuperficie(RECRIA_ESPERA_HDR_MS)
    }

    // Recriar a Surface custa um quadro preto e, em rajada (aspecto apertado
    // varias vezes), travava: as trocas JUNTAM numa so, RECRIA_ESPERA_MS depois
    // da ultima. A mesma recriacao liga o HDR da TCL (ver onRenderedFirstFrame).
    private const val RECRIA_ESPERA_MS = 350L
    // HDR/DV: recriar e caro (DispLink religa), so depois de a superficie parar.
    private const val RECRIA_ESPERA_HDR_MS = 600L
    private var recriando = false
    private var recriaAgendada = false
    private var recuperouSuperficie = false
    private var superficiePos = 0L
    private var quadroVisto = false
    // SOLTAR A SAIDA SEM ESPERAR (2.0.3). Destruir a Surface com o decoder
    // ainda ligado nela faz o Media3 esperar o fio de reproducao DENTRO do
    // surfaceDestroyed, no fio principal (setVideoOutputInternal: ate 2 s, e
    // no estouro derruba o player com timeout). Na TCL do dono o `recriar`
    // segurou o fio principal por 7470 ms (logcat 08/10 00:49:48, "Slow
    // dispatch"): controle morto, e tecla nesse meio = ANR. O pedido vai como
    // mensagem ao fio de reproducao e `depois` so roda, de volta no fio
    // principal, com o renderer ja sem a superficie: a espera do Media3 que
    // vem em seguida encontra o trabalho feito. Player liberado no meio = a
    // mensagem e descartada e `depois` nao roda (a superficie foi com ele).
    private var soltando: ExoPlayer? = null
    private fun soltarSaida(p: ExoPlayer, depois: Runnable) {
        val ini = SystemClock.elapsedRealtime()
        try {
            for (i in 0 until p.rendererCount) {
                if (p.getRendererType(i) != C.TRACK_TYPE_VIDEO) continue
                p.createMessage(p.getRenderer(i)).setType(Renderer.MSG_SET_VIDEO_OUTPUT).setPayload(null).send()
            }
            p.createMessage { _, _ ->
                Log.i(TAG, "[player] superficie: renderer soltou em ${SystemClock.elapsedRealtime() - ini} ms")
                principal.post(depois)
            }.send()
        } catch (e: Exception) {
            Log.w(TAG, "soltarSaida: $e")
            soltando = null
            recriando = false
            avaliarEstavel()
        }
    }
    private val recriar = Runnable {
        recriaAgendada = false
        // O pedido nasce antes do decoder existir (abertura da fonte): se ele
        // virou DV nativo enquanto a recriacao esperava, desistir agora e mais
        // barato que desligar a saida do decoder e religar o DispLink da TCL
        // (15 s no log do dono). O evento de superficie estavel segue normal.
        // Depois de estavel o pedido e do dono trocando o aspecto â€” recria
        // mesmo em DV, que e o unico gesto que muda a geometria do plano.
        if (decoderDv && !estavelEmitido) { avaliarEstavel(); return@Runnable }
        val p = player
        val sv = superficie
        Log.i(TAG, "[dvtrace] recriar player=${System.identityHashCode(p)} holder=${System.identityHashCode(sv?.holder)} soltando=${soltando === p} vis=${sv?.visibility} valida=${sv?.holder?.surface?.isValid}")
        if (p != null && sv != null && soltando !== p && sv.visibility == View.VISIBLE && sv.holder.surface?.isValid == true) {
            soltando = p
            recriando = true
            recuperouSuperficie = false
            superficiePos = p.currentPosition
            soltarSaida(p) {
                if (player !== p || superficie !== sv) return@soltarSaida
                val ini = SystemClock.elapsedRealtime()
                sv.visibility = View.GONE
                Log.i(TAG, "[player] superficie: destruir levou ${SystemClock.elapsedRealtime() - ini} ms no fio principal")
                principal.post {
                    if (player !== p || superficie !== sv) return@post
                    sv.visibility = View.VISIBLE
                    // Clear the association after attach events queued during destruction.
                    principal.post {
                        if (player === p && superficie === sv) {
                            soltando = null
                            recriando = false
                            avaliarEstavel()
                        }
                    }
                    Log.i(TAG, "[dvtrace] visible player=${System.identityHashCode(p)} holder=${System.identityHashCode(sv.holder)} atual=${player === p && superficie === sv}")
                    (activity as? NuvioActivity)?.devolverFoco()
                }
            }
        }
    }
    // Familias que nao recriam a superficie no HDR (RecriaHdr.kt): MStar e
    // Amlogic. A recriacao existe por causa da TCL; nelas so custa.
    private val semRecriar: Boolean by lazy {
        try {
            val nomes = android.media.MediaCodecList(android.media.MediaCodecList.REGULAR_CODECS).codecInfos
                .filter { !it.isEncoder }.map { it.name }
            val f = RecriaHdr.dispensa(nomes)
            Log.i(TAG, "[player] recriar superficie no HDR: ${f?.let { "nao ($it)" } ?: "sim"}")
            f != null
        } catch (e: Throwable) { false }
    }
    private fun recriarSuperficie(atrasoMs: Long) {
        Log.i(TAG, "[dvtrace] pedido sessao=$sessao holder=${System.identityHashCode(superficie?.holder)} atrasoMs=$atrasoMs hdr=$ultHdr quadro=$quadroVisto semRecriar=$semRecriar soltando=${soltando != null}")
        // DV nativo so dispensa a recriacao da ABERTURA (a que nasce antes de
        // a superficie estabilizar): depois de estavel, a troca de aspecto e o
        // gesto que o dono fazia na mao para o Dolby ligar â€” vetar aqui deixava
        // o plano preso na geometria de abertura e nenhum modo mudava (TCL,
        // 14/10). O veto do HDR sozinho ja cobre a transicao (hdrNaSuperficie).
        if (semRecriar || (decoderDv && !estavelEmitido)) return
        principal.removeCallbacks(estavelRun)
        principal.removeCallbacks(recriar)
        recriaAgendada = true
        principal.postDelayed(recriar, atrasoMs)
    }
    // A TCL so liga o modo HDR do painel quando a Surface nasce com o decoder
    // ja em HDR: na abertura ela nasceu antes (SDR) e o HDR so aparecia depois
    // de trocar o aspecto (dono, 30/09). Uma recriacao no primeiro quadro HDR.
    // Native DV already configures the panel. Destruction forces TCL DispLink
    // to reconnect (15 s in the captured log). Other HDR gets one recreation.
    private var hdrRecriadoPara = ""
    private var estavelEmitido = false
    private val estavelRun = Runnable {
        if (player != null && quadroVisto && !estavelEmitido) {
            estavelEmitido = true
            Log.i(TAG, "[aspect] superficie estavel (hdr=$ultHdr) sessao=$sessao soltando=${soltando != null} holder=${System.identityHashCode(superficie?.holder)}")
            ev(EV_SUPERFICIE_ESTAVEL)
        }
    }
    private fun avaliarEstavel() {
        if (!quadroVisto || estavelEmitido) return
        principal.removeCallbacks(estavelRun)
        if (recriando || recriaAgendada) return
        principal.postDelayed(estavelRun, 150L)
    }
    // Evidencia para "a TV nao acompanha o fps do filme": fps do video, modos que o
    // painel oferece e o ativo. TCL do dono (06/10): so existe 3840x2160@60, entao
    // nao ha modo para trocar; o Media3 ja vota Surface.setFrameRate sozinho.
    private fun logTaxaDeQuadros() {
        try {
            val fps = player?.videoFormat?.frameRate ?: -1f
            val d = activity?.windowManager?.defaultDisplay ?: return
            val modos = d.supportedModes.joinToString(",") { "${it.modeId}:${it.physicalWidth}x${it.physicalHeight}@${it.refreshRate}" }
            Log.i(TAG, "[quadro] video=${fps}fps tela=${d.mode.modeId}@${d.refreshRate} modos=[$modos]")
            val a = player?.audioFormat
            Log.i(TAG, "[audio] ${a?.sampleMimeType} ${a?.channelCount}ch ${a?.sampleRate}Hz atraso=${atrasoMs}ms")
        } catch (e: Exception) { Log.w(TAG, "logTaxaDeQuadros: $e") }
    }

    // --- #641: casamento da taxa de quadros (AFR) -------------------------------

    // preferredDisplayModeId: a API publica desde o API 23 (Display.Mode existe
    // desde o 1) e a que o proprio ExoPlayer usa em setVideoFrameRate; funciona
    // mesmo em aparelhos cujo SurfaceControl.Transaction nao aceita
    // Surface.setFrameRate. O modo pedido guardado aqui e restaurado no
    // liberar()/encerrar() — a TV volta ao que o usuario tinha de fabrica.
    private var afrModoAnterior = -1
    // Selo do titulo desta abertura ("" = trailer/canal): o AFR so vale para o
    // titulo — um trailer de 24 fps na home de 60 Hz nao pode apagar a tela.
    private var afrTitulo = ""

    // Escolhe o modo cuja taxa casa (ou e multiplo inteiro) do fps do video na
    // mesma resolucao atual; a tela so troca quando e de fato melhor para o
    // quadro — um fps desconhecido ou um painel sem modo compativel nao tocam
    // em nada (a TCL do dono so tem 60 Hz, e nao ha o que trocar).
    private fun afrModoPara(fps: Float, display: android.view.Display): android.view.Display.Mode? {
        if (fps <= 0f) return null
        val atual = display.mode ?: return null
        var melhor: android.view.Display.Mode? = null
        var melhorErro = Float.MAX_VALUE
        for (m in display.supportedModes) {
            if (m.physicalWidth != atual.physicalWidth || m.physicalHeight != atual.physicalHeight) continue
            // Multiplo inteiro cobre o caso 23,976/24/25/30/50/60 em painel de
            // 60 Hz (2x30) e o 120 Hz (5x24); a mesma tolerancia aceita o
            // 23,976 que a TV anuncia como 24. Sem cadencia compativel nao se
            // troca nada — um modo "mais perto" apagava a tela sem casar o
            // quadro (25 fps num painel so de 24/60 Hz).
            val razao = m.refreshRate / fps
            val inteiro = kotlin.math.abs(razao - kotlin.math.round(razao)) < 0.02f ||
                kotlin.math.abs(kotlin.math.round(m.refreshRate) - kotlin.math.round(fps)) < 0.6f
            if (!inteiro) continue
            val erro = kotlin.math.abs(m.refreshRate - fps)
            if (erro < melhorErro) { melhor = m; melhorErro = erro }
        }
        return melhor
    }

    private fun afrAplicar() {
        if (nativeAfr() != 1 || afrTitulo.isEmpty()) return
        val act = activity ?: return
        val display = act.windowManager?.defaultDisplay ?: return
        val fps = player?.videoFormat?.frameRate ?: return
        val destino = afrModoPara(fps, display) ?: return
        val atual = display.mode
        if (destino.modeId == atual.modeId) return
        val lp = act.window.attributes
        if (afrModoAnterior < 0) afrModoAnterior = atual.modeId
        if (lp.preferredDisplayModeId != destino.modeId) {
            lp.preferredDisplayModeId = destino.modeId
            act.window.attributes = lp
            Log.i(TAG, "[afr] tela ${atual.modeId}@${atual.refreshRate} -> ${destino.modeId}@${destino.refreshRate} para ${fps}fps")
        }
    }

    private fun afrRestaurar() {
        if (afrModoAnterior < 0) return
        val act = activity ?: return
        val lp = act.window.attributes
        lp.preferredDisplayModeId = afrModoAnterior
        act.window.attributes = lp
        Log.i(TAG, "[afr] tela restaurada para o modo $afrModoAnterior")
        afrModoAnterior = -1
    }
    // A casca avisa quando a tela do player sai (Voltar, saida com video
    // retido): devolve o modo do painel mesmo com o player vivo em pausa.
    @JvmStatic fun afrSair() { principal.post { afrRestaurar() } }
    private fun hdrNaSuperficie() {
        // Native DV handles the panel transition without destroying its output.
        if (semRecriar || decoderDv) return
        if (!quadroVisto || ultHdr.isEmpty() || ultHdr == "none" || ultHdr == hdrRecriadoPara) return
        hdrRecriadoPara = ultHdr
        Log.i(TAG, "HDR ($ultHdr): recria a superficie para a TV ligar o modo HDR")
        recriarSuperficie(200)
    }

    // --- escolha de faixa ----------------------------------------------------

    private fun escolherMain(tipo: Int, idx: Int) {
        if (tipo == 4) { escolherFaixaDoDoador(idx); return }
        if (tipo == 2) { atrasoMs = idx; return }
        if (tipo == 3) { tap.ligado = idx != 0; return }   // F06: escuta de PCM liga/desliga
        val p = player ?: return
        try {
            val par = p.trackSelectionParameters.buildUpon()
            if (tipo == 0) {
                val (g, i) = audios.getOrNull(idx) ?: return
                relatarAudio(sessao, "escolha indice=$idx grupoIndice=$i mime=${g.getTrackFormat(i).sampleMimeType}")
                par.setOverrideForType(TrackSelectionOverride(g.mediaTrackGroup, i))
                audioEscolhido = idx
            } else if (tipo == 1) {
                if (idx < 0) {
                    par.setTrackTypeDisabled(C.TRACK_TYPE_TEXT, true).clearOverridesOfType(C.TRACK_TYPE_TEXT)
                } else {
                    val (g, i) = legendas.getOrNull(idx) ?: return
                    par.setTrackTypeDisabled(C.TRACK_TYPE_TEXT, false)
                        .setOverrideForType(TrackSelectionOverride(g.mediaTrackGroup, i))
                }
                legendaEscolhida = idx
            } else return
            p.trackSelectionParameters = par.build()
        } catch (e: Exception) { Log.w(TAG, "escolher $tipo/$idx: $e") }
    }

    // --- eventos do player ----------------------------------------------------

    private fun ouvinte(minha: Int) = object : Player.Listener {
        private val minhaGeracao = geracaoNative
        private var liveSegmentMs = -1
        private val live = LiveWindowRecovery(
            schedule = { tarefa, atraso -> principal.postDelayed(tarefa, atraso) },
            unschedule = { tarefa -> principal.removeCallbacks(tarefa) },
            active = { atual(minha) },
            status = { prazoMs ->
                if (atual(minha)) ev(EV_LIVE_RECOVERY, prazoMs.toInt(), geracaoNative)
            },
        )
        init { recuperacaoLive = live }
        private var prontoUmaVez = false
        private var seekEm = -1L shl 40
        override fun onPlaybackStateChanged(state: Int) {
            if (!atual(minha)) return
            val p = player ?: return
            Log.i(TAG, "[player] onPlaybackStateChanged state=$state renderer=audio(${p.audioFormat?.sampleMimeType}),video(${p.videoFormat?.sampleMimeType}) loadMs=${SystemClock.elapsedRealtime() - abriuEm}")
            // Not every BUFFERING is trouble (06/11/2026 Rick and Morty): the first fill and the fill after a seek
            // (the automatic intro skip) each blocked FAST thumbnail pacing for 15 s, ~5-7 s of a ~16-20 s run.
            // Real rebuffers, errors and audio underruns still count.
            if (state == Player.STATE_READY) {
                prontoUmaVez = true
                recursosAtuais?.carga?.partida?.encerrar()
            }
            if (state == Player.STATE_BUFFERING && prontoUmaVez &&
                SystemClock.elapsedRealtime() - seekEm > SEEK_FILL_MS) { thumbnailIncidentCause = "rebuffer"; thumbnailIncidentAtMs = SystemClock.elapsedRealtime() }
            when (state) {
                Player.STATE_BUFFERING -> ev(EV_BUFFER, 0)
                Player.STATE_READY -> {
                    avisarRetomadaSemRange(p, minha)
                    if (live.ready()) Log.i(TAG, "[live] janela recuperada na mesma sessao=$minha")
                    ev(EV_BUFFER, 100)
                    Log.i(TAG, "[speed] ready parameters=${p.playbackParameters.speed} pcm=${recursosAtuais?.velocidadePcm}; awaiting native clock measurement")
                    relatarAudio(minha, "pronto volume=${p.volume} playWhenReady=${p.playWhenReady} suppression=${p.playbackSuppressionReason}")
                    if (!pronto) {
                        // Antes do EV_PRONTO: o C le o ack ao ver o "pronto".
                        if (fracaoPendente > 0) {
                            fracaoPendente = 0
                            Log.w(TAG, "[player] retomada: sem duracao antes do pronto; o C busca depois")
                            confirmarRetomada(geracaoNative, false)
                        }
                        pronto = true
                        duracaoEnviada = duracaoMs(p)
                        ev(EV_PRONTO, duracaoEnviada)
                        // Clipe de aviso do provedor e curto e nao e o titulo:
                        // o Play seguinte tem de perguntar de novo ao addon.
                        if (duracaoEnviada >= 120_000) recursosAtuais?.takeIf { it.redeDestinos == redeLivre }
                            ?.let { ultimoDestino.guardar(urlAtual, cabAtual, it.redeDestinos, it.destinos) }
                        if (p.isPlaying) ev(EV_TOCANDO)
                    }
                }
                Player.STATE_ENDED -> ev(EV_FIM)
                else -> {}
            }
            avaliarDoador(p)
            medirEstado(p)
        }

        // Pausa pedida com o player em buffer nao passa por onIsPlayingChanged
        // (ele ja estava parado): a confirmacao do C sai daqui.
        override fun onPlayWhenReadyChanged(playWhenReady: Boolean, reason: Int) {
            if (!atual(minha)) return
            val p = player ?: return
            relatarAudio(minha, "playWhenReady=$playWhenReady reason=$reason")
            if (!playWhenReady && !p.isPlaying && p.playbackState != Player.STATE_ENDED) ev(EV_PAUSADO)
            medirEstado(p)
        }

        override fun onVolumeChanged(volume: Float) {
            relatarAudio(minha, "volume=$volume")
        }

        override fun onPlaybackSuppressionReasonChanged(playbackSuppressionReason: Int) {
            relatarAudio(minha, "suppression=$playbackSuppressionReason")
        }

        override fun onIsPlayingChanged(isPlaying: Boolean) {
            if (!atual(minha)) return
            val p = player ?: return
            miniaturaTocando = isPlaying
            if (isPlaying) { miniaturaTocou = true; if (pronto) ev(EV_TOCANDO) }
            // Parar de tocar por buffer nao e pausa (o evento 7 ja disse).
            else if (!p.playWhenReady && p.playbackState != Player.STATE_ENDED) ev(EV_PAUSADO)
        }

        override fun onTimelineChanged(timeline: Timeline, reason: Int) {
            if (!atual(minha)) return
            val p = player ?: return
            val manifest = p.currentManifest as? HlsManifest
            val segmentMs = if (p.isCurrentMediaItemLive && manifest != null)
                (manifest.mediaPlaylist.targetDurationUs / 1000L).coerceIn(0L, 60_000L).toInt() else 0
            if (segmentMs != liveSegmentMs) {
                liveSegmentMs = segmentMs
                ev(EV_LIVE_SEGMENT, segmentMs, geracaoNative)
            }
            if (!pronto) { aplicarFracao(p); avisarRetomadaSemRange(p, minha); return }
            val d = duracaoMs(p)
            if (d == 0 && trocandoPar) return   // the same video, re-reading its header
            if (d != duracaoEnviada) { duracaoEnviada = d; ev(EV_PRONTO, d) }   // so a duracao muda
        }

        override fun onPositionDiscontinuity(oldPosition: Player.PositionInfo,
                                             newPosition: Player.PositionInfo, reason: Int) {
            if (!atual(minha)) return
            val p = player ?: return
            if (reason == Player.DISCONTINUITY_REASON_SEEK || reason == Player.DISCONTINUITY_REASON_SEEK_ADJUSTMENT) {
                recursosAtuais?.carga?.partida?.encerrar()
                seekEm = SystemClock.elapsedRealtime()
            }
            if (!p.isCurrentMediaItemLive) {
                Log.i(TAG, "[seek-audit] discontinuity id=$seekAuditId session=$minha reason=$reason oldMs=${oldPosition.positionMs} newMs=${newPosition.positionMs} state=${p.playbackState}")
                return
            }
            // Numeric timing only: never log media IDs, manifest URLs or labels.
            val linha = "[live] discontinuity sessao=$minha reason=$reason oldMs=${oldPosition.positionMs} newMs=${newPosition.positionMs} offsetMs=${p.currentLiveOffset} state=${p.playbackState} bufferedMs=${p.totalBufferedDuration}"
            Log.i(TAG, linha)
            try { nativeAudioLog(linha) } catch (_: UnsatisfiedLinkError) { }
        }

        override fun onRenderedFirstFrame() {
            if (!atual(minha)) return
            Log.i(TAG, "[player] onRenderedFirstFrame renderer=video loadMs=${SystemClock.elapsedRealtime() - abriuEm} sessao=$sessao hdr=$ultHdr holder=${System.identityHashCode(superficie?.holder)} soltando=${soltando != null}")
            esconderQuadro()
            ev(EV_PRIMEIRO_QUADRO)
            quadroVisto = true
            logTaxaDeQuadros()
            afrAplicar()
            hdrNaSuperficie()
            avaliarEstavel()
        }

        override fun onVideoSizeChanged(v: VideoSize) {
            if (!atual(minha)) return
            // Pixel anamorfico entra na largura: e a proporcao que o zoom do C usa.
            videoW = (v.width * v.pixelWidthHeightRatio + 0.5f).toInt()
            videoH = v.height
            ev(EV_TAMANHO, videoW, videoH)
            if (temJanela) calcularJanela() else aplicarEncaixe()
        }

        override fun onTracksChanged(tracks: Tracks) {
            if (!atual(minha)) return
            publicarFaixas(tracks)
            player?.let { avaliarDoador(it) }
            relatarPreviewAudio()
            recursosAtuais?.reserva?.controlador?.onAudioTrackSelected(
                tracks.selectedAudioFormat()?.takeIf { ordinalDoador(it) == null })
            for (g in tracks.groups) if (g.type == C.TRACK_TYPE_AUDIO) {
                for (i in 0 until g.length) if (g.isTrackSelected(i)) {
                    val f = g.getTrackFormat(i)
                    relatarAudio(minha, "selecionada grupoIndice=$i idioma=${f.language} mime=${f.sampleMimeType} canais=${f.channelCount} hz=${f.sampleRate}")
                }
            }
            publicarHdr(tracks)
        }

        override fun onCues(cueGroup: CueGroup) {
            if (!atual(minha)) return
            val texto = cueGroup.cues.mapNotNull { it.text?.toString()?.trim() }
                .filter { it.isNotEmpty() }.joinToString("\n")
            // O Media3 nao diz quando o cue acaba: estimativa pelo tamanho, e o
            // proximo grupo (inclusive o vazio) substitui antes disso.
            val dur = if (texto.isEmpty()) 0 else (800 + texto.length * 60).coerceIn(2000, 7000)
            // Cue adiado pelo atraso da legenda: um seek no meio o invalida
            // (era da posicao de antes; entregue depois, valeria no instante novo).
            val geracaoCue = cueGeracao.get()
            val entregar = Runnable {
                if (atual(minha) && geracaoCue == cueGeracao.get())
                    try { nativeLegenda(texto, dur) } catch (e: UnsatisfiedLinkError) { }
            }
            if (atrasoMs > 0) principal.postDelayed(entregar, atrasoMs.toLong()) else entregar.run()
        }

        override fun onPlayerError(error: PlaybackException) {
            if (!atual(minha)) return
            thumbnailIncidentCause = "player-error"
            thumbnailIncidentAtMs = SystemClock.elapsedRealtime()
            val exo = error as? ExoPlaybackException
            val p = player
            val status = generateSequence(error.cause) { it.cause }
                .filterIsInstance<HttpDataSource.InvalidResponseCodeException>().firstOrNull()?.responseCode
            if (limitedSession && status in listOf(403, 458, 509)) {
                live.cancel()
                if (!atual(minha)) return
                evErro(minhaGeracao, status ?: 0, C.TRACK_TYPE_UNKNOWN)
                try { nativeErroTexto("HTTP $status") } catch (_: Throwable) {}
                return
            }
            // Music owns its single refresh and quiet per-track failure.
            if (ParaleloDataSource.previa(Uri.parse(urlAtual))) {
                live.cancel()
                if (!atual(minha)) return
                evErro(minhaGeracao, status ?: error.errorCode, C.TRACK_TYPE_UNKNOWN)
                return
            }
            val recoveryTimeout = LiveWindowRecovery.timeoutForSegment(liveSegmentMs)
            if (p != null && live.recover(p, error, SystemClock.elapsedRealtime(), recoveryTimeout) {
                    Log.w(TAG, "[live] recuperacao excedeu $recoveryTimeout ms sessao=$minha; seguindo erro normal")
                    try { nativeErroTexto("${error.errorCodeName} (${error.errorCode}): recovery timeout") } catch (_: Throwable) {}
                    if (atual(minha)) evErro(minhaGeracao, error.errorCode, C.TRACK_TYPE_UNKNOWN)
                }) {
                Log.i(TAG, "[live] janela/playlist invalida code=${error.errorCode}; buscando posicao ao vivo sem trocar URL sessao=$minha")
                return
            }
            live.cancel()
            val timeout = generateSequence(error.cause) { it.cause }
                .filterIsInstance<androidx.media3.exoplayer.ExoTimeoutException>().firstOrNull()
            if (p != null && RecriaHdr.timeoutRecuperavel(error.errorCode,
                    recriando, timeout?.timeoutOperation ?: -1)) {
                // Our detach timeout must never become a source-open error.
                if (!recuperouSuperficie) {
                    recuperouSuperficie = true
                    principal.post {
                        if (!atual(minha) || player !== p) return@post
                        superficie?.let { p.setVideoSurfaceView(it) }
                        p.seekTo(superficiePos)
                        p.prepare()
                    }
                }
                return
            }
            val tipo = if (exo?.type == ExoPlaybackException.TYPE_RENDERER && p != null &&
                exo.rendererIndex in 0 until p.rendererCount) p.getRendererType(exo.rendererIndex)
                else C.TRACK_TYPE_UNKNOWN
            val renderer = when (tipo) {
                C.TRACK_TYPE_AUDIO -> "audio"
                C.TRACK_TYPE_VIDEO -> "video"
                else -> "desconhecido"
            }
            // Fatal errors can wrap the same sink/codec exception; never log raw messages.
            val causa = generateSequence(error.cause) { it.cause }.take(3)
                .joinToString(" <- ") { camposErroCausa(it) }
            val diagnostico = "${error.errorCodeName} (${error.errorCode}) renderer=$renderer erro=${camposErroCausa(error)} causa=$causa"
            Log.w(TAG, "[player] onPlayerError loadMs=${SystemClock.elapsedRealtime() - abriuEm} $diagnostico")
            try { nativeErroTexto(diagnostico) } catch (_: Throwable) {}
            // Decoder que falha nos primeiros 5 s: o recurso pode estar sendo
            // solto por outro app (ResourceConflict do Tizen); reabre uma vez.
            val cedo = SystemClock.elapsedRealtime() - abriuEm < RETRY_DECODER_MS
            val decoder = error.errorCode == PlaybackException.ERROR_CODE_DECODER_INIT_FAILED ||
                error.errorCode == PlaybackException.ERROR_CODE_DECODING_FAILED
            val audioFallback = decoder && tipo == C.TRACK_TYPE_AUDIO && !preferirFfmpegAudio
            // The other file's audio (or joining it) failed for good: this file's own, at the same place.
            val doPar = doadorPedido != null && (exo?.type == ExoPlaybackException.TYPE_UNEXPECTED ||
                error.cause is MergingMediaSource.IllegalMergeException || (tipo == C.TRACK_TYPE_AUDIO && !audioFallback))
            if (doPar) doadorSaiu("${error.errorCodeName} (${error.errorCode})")
            if (doPar || audioFallback || (decoder && cedo && !retentou && !preferirFfmpegAudio)) {
                if (!doPar) retentou = true
                if (audioFallback) preferirFfmpegAudio = true
                val u = urlAtual
                val c = cabAtual
                val inicio = player?.currentPosition?.takeIf { it > 0 }?.coerceAtMost(Int.MAX_VALUE.toLong())?.toInt()
                    ?: inicioAtualMs
                val geracao = minhaGeracao
                val pedido = pedidoAtivo
                val fracao = if (inicio > 0) 0 else fracaoAtual
                principal.postDelayed({ if (atual(minha)) abrirMain(u, c, true, inicio, geracao, pedido, fracao) }, 400)
                return
            }
            if (!atual(minha)) return
            evErro(minhaGeracao, error.errorCode, tipo)
        }
    }

    private fun analitico(minha: Int) = object : AnalyticsListener {
        // Per listener/session and callback/exception type, on the main looper.
        // First occurrence immediately, then at most once every 30 seconds.
        private val errosAudio = HashMap<Pair<String, Class<*>>, Pair<Long, Long>>()
        private fun relatarErroAudio(tipo: String, erro: Exception) {
            if (!atual(minha)) return
            val chave = tipo to erro.javaClass
            val anterior = errosAudio[chave]
            val agora = SystemClock.elapsedRealtime()
            val ocorrencias = (anterior?.second ?: 0L) + 1L
            if (anterior != null && agora - anterior.first < 30_000L) {
                errosAudio[chave] = anterior.first to ocorrencias
                return
            }
            errosAudio[chave] = agora to ocorrencias
            relatarAudio(minha, "$tipo ${camposErroAudio(erro)} repeticoes=${ocorrencias - 1L}")
        }

        override fun onAudioDecoderInitialized(eventTime: AnalyticsListener.EventTime, decoderName: String,
                                               initializedTimestampMs: Long, initializationDurationMs: Long) {
            relatarAudio(minha, "decoder=$decoderName initMs=$initializationDurationMs")
        }

        override fun onAudioInputFormatChanged(eventTime: AnalyticsListener.EventTime, format: Format,
                                               decoderReuseEvaluation: DecoderReuseEvaluation?) {
            relatarAudio(minha, "entrada mime=${format.sampleMimeType} canais=${format.channelCount} hz=${format.sampleRate}")
        }

        override fun onAudioTrackInitialized(eventTime: AnalyticsListener.EventTime, audioTrackConfig: AudioSink.AudioTrackConfig) {
            relatarAudio(minha, "AudioTrack encoding=${audioTrackConfig.encoding} hz=${audioTrackConfig.sampleRate} canaisMask=${audioTrackConfig.channelConfig} offload=${audioTrackConfig.offload} tunneling=${audioTrackConfig.tunneling}")
        }

        override fun onAudioPositionAdvancing(eventTime: AnalyticsListener.EventTime, playoutStartSystemTimeMs: Long) {
            relatarAudio(minha, "AudioTrack avancando inicioMs=$playoutStartSystemTimeMs")
        }

        override fun onAudioSinkError(eventTime: AnalyticsListener.EventTime, audioSinkError: Exception) {
            relatarErroAudio("sink", audioSinkError)
        }

        override fun onAudioCodecError(eventTime: AnalyticsListener.EventTime, audioCodecError: Exception) {
            relatarErroAudio("codec", audioCodecError)
        }

        override fun onDroppedVideoFrames(eventTime: AnalyticsListener.EventTime, droppedFrames: Int, elapsedMs: Long) {
            if (atual(minha)) quadrosPerdidos += droppedFrames
        }

        // Audible gaps: logged with their time so on-device thumbnail work can be lined up against them.
        override fun onAudioUnderrun(eventTime: AnalyticsListener.EventTime, bufferSize: Int, bufferSizeMs: Long, elapsedSinceLastFeedMs: Long) {
            if (!atual(minha)) return
            thumbnailIncidentCause = "audio-underrun"
            thumbnailIncidentAtMs = SystemClock.elapsedRealtime()
            audioFalhas++
            if(AudioFeedDiagnostics.enabled) {
                val callbackMs=SystemClock.elapsedRealtime()
                Log.i("AudioFeedTrace","underrun eventElapsedMs=${eventTime.realtimeMs} callbackElapsedMs=$callbackMs callbackDelayMs=${callbackMs-eventTime.realtimeMs} sinkBufferMs=$bufferSizeMs lastFeedGapMs=$elapsedSinceLastFeedMs")
                android.os.Trace.beginSection("NuvioAudioUnderrunCallback");android.os.Trace.endSection()
                AudioFeedDiagnostics.report(force=true)
            }
            Log.w(TAG, "[player] audio underrun #$audioFalhas: buffer ${bufferSizeMs} ms, ${elapsedSinceLastFeedMs} ms since the last feed")
        }

        override fun onVideoDecoderInitialized(
            eventTime: AnalyticsListener.EventTime, decoderName: String,
            initializedTimestampMs: Long, initializationDurationMs: Long
        ) {
            if (!atual(minha)) return
            // DV so conta com decoder DV de verdade: OMX.dolby.* / c2.dolby.* e,
            // na MediaTek, c2.mtk.dvhe.* / c2.mtk.dvav.* (TCL Smart TV Pro: o
            // painel engatou Dolby Vision e o selo dizia HDR10, 30/09/2026).
            Log.i(TAG, "[player] decoder de video: $decoderName")
            decoderDv = decoderDolby(decoderName)
            player?.let { publicarHdr(it.currentTracks) }
        }
    }

    // A duracao chega na timeline assim que o container e lido (MKV: Info +
    // Cues; MP4: moov), antes de o periodo preparar e decodificar. O seek
    // aqui troca o ponto de partida sem um primeiro quadro em 0.
    private fun aplicarFracao(p: ExoPlayer) {
        val f = fracaoPendente
        if (f <= 0) return
        if (p.isCurrentMediaItemLive) {
            fracaoPendente = 0; confirmarRetomada(geracaoNative, false); return
        }
        val d = p.duration
        if (d == C.TIME_UNSET || d <= 1000L || !p.isCurrentMediaItemSeekable) return
        val alvo = pontoDaFracao(d, f, nativeRetomarMinMs())
        fracaoPendente = 0
        if (alvo <= 0L) {
            // A abertura ja esta no comeco: nenhum seek aqui, e o ack "sem ponto" evita o do C.
            Log.i(TAG, "[player] retomada na preparacao: ${f / 100}.${"%02d".format(f % 100)}% de ${d} ms nao passa do piso; comeca do inicio")
            confirmarRetomada(geracaoNative, false); return
        }
        try {
            p.seekTo(alvo)
            Log.i(TAG, "[player] retomada na preparacao: ${alvo} ms de ${d} ms (${f / 100}.${"%02d".format(f % 100)}%)")
            confirmarRetomada(geracaoNative, true)
        } catch (e: Exception) {
            Log.w(TAG, "retomada por percentual recusada: $e")
            confirmarRetomada(geracaoNative, false)
        }
    }

    private fun duracaoMs(p: ExoPlayer): Int {
        val d = p.duration
        return if (d == C.TIME_UNSET || p.isCurrentMediaItemLive) 0 else d.coerceIn(0L, Int.MAX_VALUE.toLong()).toInt()
    }

    // Lista para o C: audio com decoder e legenda de texto suportada. So manda
    // quando a LISTA muda; troca de selecao nao reenvia (o C reiniciaria a
    // legenda). Legenda sobe sempre desligada.
    private fun publicarFaixas(tracks: Tracks) {
        if (trocandoPar && tracks.groups.isEmpty()) return   // between two sources of the same video
        val a = ArrayList<Pair<Tracks.Group, Int>>()
        val l = ArrayList<Pair<Tracks.Group, Int>>()
        val deFora = ArrayList<Pair<Tracks.Group, Int>>()
        var temAudio = false
        for (g in tracks.groups) {
            for (i in 0 until g.length) {
                if (g.type == C.TRACK_TYPE_AUDIO && ordinalDoador(g.getTrackFormat(i)) != null) {
                    if (g.isTrackSupported(i) && deFora.size < FAIXAS_MAX) deFora.add(g to i)
                } else if (g.type == C.TRACK_TYPE_AUDIO) {
                    temAudio = true
                    if (g.isTrackSupported(i) && a.size < FAIXAS_MAX) a.add(g to i)
                } else if (g.type == C.TRACK_TYPE_TEXT && g.isTrackSupported(i) && l.size < FAIXAS_MAX) {
                    l.add(g to i)
                }
            }
        }
        // Audio no arquivo e nenhum com decoder: o video segue mudo e o C avisa.
        if (temAudio && a.isEmpty() && !avisouSemAudio) { avisouSemAudio = true; ev(EV_AUDIO_SEM_DECODER) }

        val sig = StringBuilder()
        for ((g, i) in a) sig.append('a').append(idProprio(g.getTrackFormat(i))).append(g.getTrackFormat(i).language).append(';')
        for ((g, i) in l) sig.append('l').append(idProprio(g.getTrackFormat(i))).append(g.getTrackFormat(i).language).append(';')
        val nova = sig.toString()
        audiosDoador = deFora
        if (nova == assinatura) {
            if (trocandoPar) { trocandoPar = false; audios = a; legendas = l; religarEscolhas() }
            devolverListaPropria()
            return
        }
        trocandoPar = false
        doadorTocando = false; devolverLista = false   // the whole list goes to C below: the other file's again after it
        audioEscolhido = -1; legendaEscolhida = -1
        val tinhaLegenda = legendas.isNotEmpty()
        assinatura = nova
        audios = a
        legendas = l
        if (a.isEmpty() && l.isEmpty()) return
        // Lista de legendas mudou: a escolha antiga nao vale (o C zera legAtual).
        if (tinhaLegenda || l.isNotEmpty()) {
            player?.let {
                it.trackSelectionParameters = it.trackSelectionParameters.buildUpon()
                    .setTrackTypeDisabled(C.TRACK_TYPE_TEXT, true).clearOverridesOfType(C.TRACK_TYPE_TEXT).build()
            }
        }
        try {
            var sel = -1
            for ((n, par) in a.withIndex()) {
                val (g, i) = par
                if (sel < 0 && g.isTrackSelected(i)) sel = n
                val fmt = g.getTrackFormat(i)
                nativeFaixa(0, n, fmt.language ?: "", 0, "", fmt.sampleMimeType ?: "", fmt.channelCount.coerceAtLeast(0), -1)
            }
            for ((n, par) in l.withIndex()) {
                val f = par.first.getTrackFormat(par.second)
                val flags = (if (f.selectionFlags and C.SELECTION_FLAG_FORCED != 0) 1 else 0) or
                    (if (f.roleFlags and C.ROLE_FLAG_DESCRIBES_MUSIC_AND_SOUND != 0) 2 else 0)
                val trilhaMkv = if (f.containerMimeType == MimeTypes.VIDEO_MATROSKA || f.containerMimeType == MimeTypes.VIDEO_WEBM)
                    idProprio(f)?.toIntOrNull() ?: -1 else -1
                // Media3 1.8 transcodifica legendas durante a extracao: sampleMimeType vira
                // application/x-media3-cues e o MIME original (text/x-ssa) fica em codecs.
                val mimeLeg = if (f.sampleMimeType == MimeTypes.APPLICATION_MEDIA3_CUES && !f.codecs.isNullOrEmpty())
                    f.codecs!! else f.sampleMimeType ?: ""
                nativeFaixa(1, n, f.language ?: "", flags, f.label ?: "", mimeLeg, 0, trilhaMkv)
            }
            nativeFaixasFim(sel, -1)
            listaDele = false
        } catch (e: UnsatisfiedLinkError) { Log.w(TAG, "faixas sem lib: $e") }
    }

    // --- audio de outra fonte (AudioDeOutraFonte.kt; contrato em src/audioext.h) ---

    private const val DOA_TOCANDO = 1
    private const val DOA_FALHOU = 2
    private const val DOA_CENA = 3
    private const val DOA_LENTO = 4
    private const val DOA_CASOU = 5
    // A donor that holds the picture this long is dropped, before the core's own reconnection (30 s).
    private const val DOA_TRAVA_MS = 15_000L

    @Volatile private var doadorProximo: PedidoDoador? = null
    private var doadorDaAbertura: PedidoDoador? = null
    private var doadorPedido: PedidoDoador? = null
    private var doadorPendente: PedidoDoador? = null   // its header is being read, over what plays
    private var doador: DoadorAudio? = null
    private var doadorTocando = false
    private var doadorConferido = false
    private var doadorCobertura = 0
    private var doadorTravas = 0
    private var doadorTravadoEm = 0L
    private var doadorPreAbrindo: SondaDoador? = null
    private var trocandoPar = false
    private var devolverLista = false
    private var listaDele = false                      // the audio list C has is the other file's
    private var audiosDoador = ArrayList<Pair<Tracks.Group, Int>>()
    private var audioEscolhido = -1
    private var legendaEscolhida = -1

    /** The merged source puts "0:" before the ids of the video's own file. */
    private fun idProprio(f: Format): String? = if (doador != null) f.id?.removePrefix("0:") else f.id

    // From C, any thread. vivo = 0: for the next open; 1: now, on what plays.
    // An empty url asks for the file's own audio.
    @JvmStatic fun outroAudio(geracao: Int, vivo: Int, url: String, cab: String, idiomas: String, faixa: Int, offsetMs: Int,
                              dicaIdioma: String, dicaCodec: String, dicaTitulo: String, dicaCanais: Int) {
        val ped = if (url.isEmpty()) null else PedidoDoador(geracao, url, cab, idiomas, faixa, offsetMs,
            if (dicaIdioma.isEmpty() && dicaCodec.isEmpty()) null else DicaFaixa(dicaIdioma, dicaCodec, dicaTitulo, dicaCanais))
        if (vivo == 0) { doadorProximo = ped; return }
        val sessaoPedida = pedidos.get()
        principal.post {
            if (sessaoPedida != pedidos.get() || pedidoAtivo != sessaoPedida) return@post
            if (ped != null) usarDoador(ped) else usarProprio()
        }
    }

    // CH+/CH-: the audio alone is read again at the new place, from the buffer.
    @JvmStatic fun doadorAjustar(offsetMs: Int) {
        principal.post {
            // Kept in the request too: a version still opening, or a reopen (decoder fallback), starts from it.
            doadorDaAbertura?.offsetMs = offsetMs
            doadorPendente?.let { it.offsetMs = offsetMs; return@post }
            doadorPedido?.offsetMs = offsetMs
            val d = doador ?: return@post
            if (doadorPedido == null || d.offsetUs == offsetMs * 1000L) return@post
            d.offsetUs = offsetMs * 1000L
            relatarAudio(sessao, "outra fonte: sincronia $offsetMs ms")
            val r = recursosAtuais ?: return@post
            player?.let { r.escolha.usarDoador = coberto(d, it.currentPosition) == 0 }
            r.seletor?.refazer()
        }
    }

    // "Match automatically": both files read around the picture, next to playback.
    private var doadorCasando: CasadorAudio? = null
    @JvmStatic fun doadorCasar(offsetMs: Int, dicaMs: Int) {
        principal.post {
            val ped = doadorPedido ?: return@post
            val act = activity ?: return@post
            val p = player ?: return@post
            doadorCasando?.cancelar()
            val c = CasadorAudio(act.applicationContext, urlAtual, cabAtual, audioEscolhido, ped.url, ped.cab,
                recursosAtuais?.escolha?.ordinal ?: ped.faixa, p.currentPosition, offsetMs, dicaMs)
            doadorCasando = c
            relatarAudio(sessao, "outra fonte: casando em ${p.currentPosition} ms, sincronia $offsetMs ms, dica $dicaMs ms")
            Thread({
                val res = c.executar()
                principal.post {
                    if (doadorCasando !== c) return@post
                    doadorCasando = null
                    if (doadorPedido?.url == ped.url) doadorPedido?.let { avisarDoador(it, DOA_CASOU, 0, res) }
                }
            }, "nv-doador-casa").start()
        }
    }
    @JvmStatic fun doadorCasarParar() { principal.post { pararDeCasar() } }
    private fun pararDeCasar() { doadorCasando?.cancelar(); doadorCasando = null }

    private fun montarPar(act: Activity, r: RecursosPlayer, url: String, ped: PedidoDoador, posMs: Long): MediaSource {
        val d = DoadorAudio(ped.url, ped.offsetMs) { principal.post { player?.let { p -> avaliarDoador(p) } } }
        doador = d; doadorPedido = ped
        doadorTocando = false; doadorConferido = false; doadorCobertura = 0
        doadorTravas = 0; doadorTravadoEm = 0L; devolverLista = false
        r.escolha.pedido = ped
        r.escolha.usarDoador = coberto(d, posMs) == 0
        val video = FonteComDuracao(r.fabricaMidia.createMediaSource(itemMidia(url))) { t ->
            if (!t.isEmpty) t.getWindow(0, Timeline.Window()).durationUs.let { if (it != C.TIME_UNSET) d.videoFimUs = it }
        }
        return MergingMediaSource(false, false, video, FonteDoador(act, ped.cab, d))
    }

    private fun usarDoador(ped: PedidoDoador) {
        val act = activity ?: return
        val r = recursosAtuais ?: return
        doadorPreAbrindo?.cancelar(); doadorPreAbrindo = null; doadorPendente = null
        val d = doador
        if (d != null && d.url == ped.url && !d.caiu) {   // the same file: another track, or back to it
            doadorPedido = ped
            d.offsetUs = ped.offsetMs * 1000L
            r.escolha.pedido = ped
            r.escolha.usarDoador = coberto(d, player?.currentPosition ?: 0L) == 0
            doadorTocando = false; devolverLista = false
            r.seletor?.refazer()
            return
        }
        // Its header first, over what plays: a dead link or a clip in place of
        // the file is known before the picture stops for anything.
        val s = SondaDoador(act.applicationContext, ped.url, ped.cab, (player?.let { duracaoMs(it) } ?: 0) / 1000L)
        doadorPreAbrindo = s; doadorPendente = ped
        val minha = sessao
        Thread({
            s.executar()
            principal.post {
                if (doadorPreAbrindo !== s || !atual(minha)) return@post
                doadorPreAbrindo = null
                if (s.n <= 0) {
                    usarProprio()   // the version that was playing goes too: C is back to this file's audio
                    avisarDoador(ped, DOA_FALHOU, 0, s.motivo)
                    return@post
                }
                val p = player ?: return@post
                // Idle: about to be opened again, which takes doadorPendente.
                if (p.playbackState == Player.STATE_IDLE || p.playbackState == Player.STATE_ENDED) return@post
                doadorPendente = null
                val pos = p.currentPosition
                relatarAudio(minha, "outra fonte: troca em $pos ms, sincronia ${ped.offsetMs} ms")
                trocandoPar = true
                p.setMediaSource(montarPar(act, r, urlAtual, ped, pos), pos)
                p.prepare()
            }
        }, "nv-doador-abre").start()
    }

    // The pair stays joined: coming back to the other file costs nothing.
    private fun usarProprio() {
        pararDeCasar()
        doadorPreAbrindo?.cancelar(); doadorPreAbrindo = null; doadorPendente = null
        if (doadorPedido == null) return
        doadorPedido = null
        doadorTocando = false
        soltarEscolha()
        relatarAudio(sessao, "outra fonte: volta ao audio deste arquivo")
    }

    private fun soltarEscolha() {
        val r = recursosAtuais ?: return
        devolverLista = listaDele
        r.escolha.usarDoador = false
        r.escolha.pedido = null
        r.seletor?.refazer()
        devolverListaPropria()   // this file's audio was already playing (past the other's end): no track event comes
    }

    private fun esquecerDoador() {
        // A reopen in the middle of a match: C is told, or it would wait for the result for good.
        if (doadorCasando != null) doadorPedido?.let { avisarDoador(it, DOA_CASOU, 0, "0") }
        pararDeCasar()
        doadorPreAbrindo?.cancelar(); doadorPreAbrindo = null; doadorPendente = null
        doadorPedido = null; doador = null
        doadorTocando = false; trocandoPar = false; devolverLista = false; listaDele = false
        audiosDoador = ArrayList()
    }

    private fun avisarDoador(ped: PedidoDoador, evento: Int, a: Int, texto: String = "") {
        relatarAudio(sessao, "outra fonte: evento=$evento a=$a $texto")
        try { nativeDoador(ped.geracao, evento, a, texto) } catch (e: UnsatisfiedLinkError) { Log.w(TAG, "doador sem lib: $e") }
    }

    private fun doadorSaiu(motivo: String) {
        val ped = doadorPedido ?: return
        doadorPedido = null; doador?.cair(motivo); doadorTocando = false
        pararDeCasar()
        soltarEscolha()
        avisarDoador(ped, DOA_FALHOU, 0, motivo)
    }

    private fun coberto(d: DoadorAudio, posMs: Long): Int {
        val dur = d.duracaoUs; val video = d.videoFimUs
        return cobertura(posMs, d.offsetUs / 1000L, if (dur == C.TIME_UNSET || video == C.TIME_UNSET) 0L else dur / 1000L,
            if (video == C.TIME_UNSET) 0L else video / 1000L)
    }

    /** A place the other file lacks plays with this file's audio; before a seek, so that it lands on the right one. */
    private fun cobrirDoador(p: ExoPlayer, posMs: Long) {
        val d = doador ?: return
        val r = recursosAtuais ?: return
        if (doadorPedido == null || d.caiu) return
        val usar = coberto(d, posMs) == 0
        if (usar == r.escolha.usarDoador) return
        r.escolha.usarDoador = usar
        r.seletor?.refazer()
    }

    private fun avaliarDoador(p: ExoPlayer) {
        val d = doador ?: return
        val ped = doadorPedido ?: return
        d.motivo?.let { doadorSaiu(it); return }
        if (trocandoPar || !d.preparado || p.currentTracks.groups.isEmpty()) return
        if (audiosDoador.isEmpty()) { doadorSaiu("sem decodificador para o áudio dela"); return }
        val dur = d.duracaoUs / 1_000_000L; val video = d.videoFimUs / 1_000_000L
        if (!doadorConferido && d.duracaoUs != C.TIME_UNSET && d.videoFimUs != C.TIME_UNSET) {
            doadorConferido = true
            // The same two checks as the converter (doador_tpk.c conferirDoador).
            if (dur < DOADOR_CLIPE_S && video > 600) { doadorSaiu(DOADOR_NAO_PRONTO); return }
            if (dur < video / 2) { doadorSaiu("a outra versão dura $dur s e este arquivo $video s"); return }
        }
        cobrirDoador(p, p.currentPosition)
        if (p.playbackState != Player.STATE_READY) return
        val onde = coberto(d, p.currentPosition)
        if (!doadorTocando) {
            val sel = escolherFaixaDoador(audiosDoador.map { (g, i) -> g.getTrackFormat(i).let { faixaDoador(ordinalDoador(it) ?: -1, it) } },
                ped.faixa, ped.dica, ped.idiomas)
            if (onde == 0 && !audiosDoador[sel].let { (g, i) -> g.isTrackSelected(i) }) return   // on its way
            doadorTocando = true
            avisarDoador(ped, DOA_TOCANDO, if (doadorConferido) (dur - video).toInt() else 0)
            mandarAudios(audiosDoador, sel, -2)
        }
        if (onde != doadorCobertura) {
            doadorCobertura = onde
            avisarDoador(ped, DOA_CENA, if (onde < 0) 1 else if (onde > 0) 6 else 2)
        }
    }

    // The video's loader waits for the slower of the two files. When that is
    // the other one, three stops are worth a word and a long one ends it.
    private fun vigiarDoador(p: ExoPlayer) {
        val d = doador ?: return
        val ped = doadorPedido ?: return
        val r = recursosAtuais ?: return
        val agora = SystemClock.elapsedRealtime()
        val preso = doadorTocando && r.escolha.usarDoador && p.playbackState == Player.STATE_BUFFERING && p.playWhenReady &&
            d.bufferFimUs / 1000L <= p.bufferedPosition + 100L
        if (!preso) { doadorTravadoEm = 0L; return }
        if (doadorTravadoEm == 0L) {
            doadorTravadoEm = agora
            if (!thumbnailSeekRecent() && ++doadorTravas == 3) avisarDoador(ped, DOA_LENTO, 2)
        } else if (agora - doadorTravadoEm >= DOA_TRAVA_MS) doadorSaiu("timeout")
    }

    private fun escolherFaixaDoDoador(idx: Int) {
        val ped = doadorPedido ?: return
        val r = recursosAtuais ?: return
        val (g, i) = audiosDoador.getOrNull(idx) ?: return
        val novo = PedidoDoador(ped.geracao, ped.url, ped.cab, ped.idiomas, ordinalDoador(g.getTrackFormat(i)) ?: return, ped.offsetMs, null)
        doadorPedido = novo
        r.escolha.pedido = novo
        r.seletor?.refazer()
    }

    // The tracks are the same, their groups are new objects (another source): what was picked, picked again.
    private fun religarEscolhas() {
        val p = player ?: return
        val par = p.trackSelectionParameters.buildUpon()
        audios.getOrNull(audioEscolhido)?.let { (g, i) -> par.setOverrideForType(TrackSelectionOverride(g.mediaTrackGroup, i)) }
        legendas.getOrNull(legendaEscolhida)?.let { (g, i) ->
            par.setTrackTypeDisabled(C.TRACK_TYPE_TEXT, false).setOverrideForType(TrackSelectionOverride(g.mediaTrackGroup, i))
        }
        p.trackSelectionParameters = par.build()
    }

    private fun devolverListaPropria() {
        if (!devolverLista) return
        val sel = audios.indexOfFirst { (g, i) -> player?.currentTracks?.groups?.any { it.mediaTrackGroup == g.mediaTrackGroup && it.isTrackSelected(i) } == true }
        if (sel < 0 && audios.isNotEmpty()) return
        devolverLista = false
        mandarAudios(audios, sel, -3)
    }

    /** Only the audio list: -2 the other file's tracks, -3 this file's again. The subtitles stay as they are. */
    private fun mandarAudios(v: List<Pair<Tracks.Group, Int>>, sel: Int, qual: Int) {
        try {
            for ((n, par) in v.withIndex()) {
                val f = par.first.getTrackFormat(par.second)
                // Another file's track goes by its place in that file (audioext_faixa).
                nativeFaixa(0, ordinalDoador(f) ?: n, f.language ?: "", 0, if (qual == -2) f.label ?: "" else "", f.sampleMimeType ?: "",
                    f.channelCount.coerceAtLeast(0), -1)
            }
            nativeFaixasFim(sel, qual)
            listaDele = qual == -2
        } catch (e: UnsatisfiedLinkError) { Log.w(TAG, "faixas sem lib: $e") }
    }

    // Tracks of a version for the menus (audioext_sondar). C polls from its own thread.
    private val sondas = java.util.concurrent.ConcurrentHashMap<Int, SondaDoador>()
    private val sondaSeq = AtomicInteger()
    // videoMs: the length of the title that plays, 0 none.
    @JvmStatic fun doadorSondar(url: String, cab: String, videoMs: Int): Int {
        val ctx = contexto() ?: return 0
        val s = SondaDoador(ctx, url, cab, videoMs / 1000L)
        val id = sondaSeq.incrementAndGet()
        sondas[id] = s
        Thread({ s.executar() }, "nv-doador-sonda").start()
        return id
    }
    /** null = still reading; else the count, then one record (0x1E) of 0x1F fields per track. */
    @JvmStatic fun doadorSondaResultado(id: Int): String? {
        val s = sondas[id] ?: return "-1"
        if (s.n == -2) return null
        sondas.remove(id)
        fun limpo(t: String) = t.replace('\u001e', ' ').replace('\u001f', ' ')
        return s.n.toString() + s.faixas.joinToString("") {
            "\u001e${it.ordinal}\u001f${it.canais}\u001f${limpo(it.codec)}\u001f${limpo(it.idioma)}\u001f${limpo(it.titulo)}"
        }
    }
    @JvmStatic fun doadorSondaCancelar(id: Int) { sondas.remove(id)?.cancelar() }

    // HDR do Format do video selecionado; Atmos do audio selecionado (E-AC-3
    // JOC). Dolby Vision so quando o decoder escolhido e DV. Manda so se mudou.
    private fun publicarHdr(tracks: Tracks) {
        var hdr = "none"
        var dv = 0
        var atmos = 0
        for (g in tracks.groups) {
            for (i in 0 until g.length) {
                if (!g.isTrackSelected(i)) continue
                val f = g.getTrackFormat(i)
                if (g.type == C.TRACK_TYPE_VIDEO) {
                    val t = f.colorInfo?.colorTransfer
                    if (f.sampleMimeType == MimeTypes.VIDEO_DOLBY_VISION && decoderDv) { hdr = "DolbyVision"; dv = 1 }
                    else if (t == C.COLOR_TRANSFER_ST2084) hdr = "HDR10"
                    else if (t == C.COLOR_TRANSFER_HLG) hdr = "HLG"
                } else if (g.type == C.TRACK_TYPE_AUDIO && f.sampleMimeType == MimeTypes.AUDIO_E_AC3_JOC) {
                    atmos = 1
                }
            }
        }
        if (hdr == ultHdr && dv == ultDv && atmos == ultAtmos) return
        Log.i(TAG, "[dvtrace] hdr sessao=$sessao $ultHdr->$hdr decoderDv=$decoderDv quadro=$quadroVisto estavel=$estavelEmitido soltando=${soltando != null}")
        ultHdr = hdr; ultDv = dv; ultAtmos = atmos
        try { nativeHdr(hdr, dv, atmos) } catch (e: UnsatisfiedLinkError) { }
        hdrNaSuperficie()
    }
}
