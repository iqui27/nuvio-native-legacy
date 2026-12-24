@file:OptIn(androidx.media3.common.util.UnstableApi::class)

package space.nuvio.nativelegacy

import android.content.Context
import android.net.Uri
import android.os.SystemClock
import android.util.Log
import android.util.SparseArray
import androidx.media3.common.C
import androidx.media3.common.DataReader
import androidx.media3.common.Format
import androidx.media3.common.MediaItem
import androidx.media3.common.MimeTypes
import androidx.media3.common.Timeline
import androidx.media3.common.TrackGroup
import androidx.media3.common.util.ParsableByteArray
import androidx.media3.common.util.Util
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultDataSource
import androidx.media3.datasource.DefaultHttpDataSource
import androidx.media3.decoder.DecoderInputBuffer
import androidx.media3.exoplayer.FormatHolder
import androidx.media3.exoplayer.LoadingInfo
import androidx.media3.exoplayer.MediaExtractorCompat
import androidx.media3.exoplayer.RendererCapabilities
import androidx.media3.exoplayer.SeekParameters
import androidx.media3.exoplayer.source.MediaPeriod
import androidx.media3.exoplayer.source.MediaSource
import androidx.media3.exoplayer.source.ProgressiveMediaSource
import androidx.media3.exoplayer.source.SampleStream
import androidx.media3.exoplayer.source.TrackGroupArray
import androidx.media3.exoplayer.source.WrappingMediaSource
import androidx.media3.exoplayer.trackselection.AdaptiveTrackSelection
import androidx.media3.exoplayer.trackselection.BaseTrackSelection
import androidx.media3.exoplayer.trackselection.DefaultTrackSelector
import androidx.media3.exoplayer.trackselection.ExoTrackSelection
import androidx.media3.exoplayer.trackselection.MappingTrackSelector
import androidx.media3.exoplayer.upstream.BandwidthMeter
import androidx.media3.extractor.DefaultExtractorsFactory
import androidx.media3.extractor.DiscardingTrackOutput
import androidx.media3.extractor.Extractor
import androidx.media3.extractor.ExtractorInput
import androidx.media3.extractor.ExtractorOutput
import androidx.media3.extractor.ExtractorsFactory
import androidx.media3.extractor.PositionHolder
import androidx.media3.extractor.SeekMap
import androidx.media3.extractor.SniffFailure
import androidx.media3.extractor.TrackOutput
import java.io.IOException
import java.util.concurrent.atomic.AtomicInteger

// AUDIO DE OUTRA FONTE no Android (contrato em src/audioext.h). A imagem do
// arquivo escolhido e a faixa de audio de outro arquivo do mesmo titulo tocam
// num ExoPlayer so: MergingMediaSource(arquivo, doador). O arquivo e o filho 0,
// entao a linha do tempo, a duracao e as legendas sao sempre as dele.
//
// O doador e um ProgressiveMediaSource proprio (cabecalhos proprios) com tres
// camadas em volta, porque o Merging sozinho nao faz o que o pedido precisa:
//  * extratores que so guardam audio: o video do doador passa pela rede mas nao
//    ocupa a memoria do buffer;
//  * um periodo que desloca o tempo (sincronia ao vivo), termina junto com o
//    video quando o doador e mais longo, guarda uns segundos ja tocados (um
//    passo de 50 ms nao volta a rede) e nunca derruba a imagem: erro de rede do
//    doador vira fim do audio dele e um aviso;
//  * a escolha da faixa, que troca SO o audio, sem recarregar o video.

private const val TAG = "NvDoador"
internal const val DOADOR_ID = "nvdoador-"
private const val DOADOR_RETEM_US = 8_000_000L
// Menor que o prazo de reconexao do nucleo (30 s): quem desiste primeiro e o
// doador, nunca o video.
internal const val DOADOR_ABRIR_MS = 20_000L
internal const val DOADOR_CLIPE_S = 120
internal const val DOADOR_NAO_PRONTO =
    "External audio: this version is not ready on the debrid service yet (placeholder clip)"

internal class DicaFaixa(val idioma: String, val codec: String, val titulo: String, val canais: Int)

/** What the C core asked for (audioext.h): the marked version and how to pick its track. */
internal class PedidoDoador(
    val geracao: Int, val url: String, val cab: String, val idiomas: String,
    val faixa: Int, @Volatile var offsetMs: Int, val dica: DicaFaixa?,
)

internal data class FaixaDoador(val ordinal: Int, val idioma: String, val codec: String, val canais: Int, val titulo: String)

/** Short codec name of a MIME type; a short name comes back as it is. */
internal fun codecCurto(mime: String?): String = when (mime) {
    null -> ""
    MimeTypes.AUDIO_AAC -> "aac"
    MimeTypes.AUDIO_AC3 -> "ac3"
    MimeTypes.AUDIO_E_AC3, MimeTypes.AUDIO_E_AC3_JOC -> "eac3"
    MimeTypes.AUDIO_AC4 -> "ac4"
    MimeTypes.AUDIO_TRUEHD -> "truehd"
    MimeTypes.AUDIO_DTS, MimeTypes.AUDIO_DTS_HD, MimeTypes.AUDIO_DTS_EXPRESS, MimeTypes.AUDIO_DTS_X -> "dts"
    MimeTypes.AUDIO_MPEG -> "mp3"
    MimeTypes.AUDIO_MPEG_L2 -> "mp2"
    MimeTypes.AUDIO_RAW -> "pcm"
    else -> mime.removePrefix("audio/").take(23)
}

private fun baixoAscii(s: String): String = buildString(s.length) {
    for (c in s) append(if (c in 'A'..'Z') (c.code + 32).toChar() else c)
}

// The same ISO 639-2/T aliases as src/linguas.c: MKV labels "por"/"eng" while
// MP4 and the app prefer "pt"/"en", and comparing the raw tags misses the common language.
private val familiasAudio = mapOf(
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

internal fun idiomaCurto(codigo: String?): String {
    val c = baixoAscii(codigo?.trim().orEmpty())
    if (c.isEmpty() || c == "und" || c == "unknown" || c == "zxx") return ""
    familiasAudio[c]?.let { return it }
    val n = baixoAscii(Util.normalizeLanguageCode(c).orEmpty())
    familiasAudio[n]?.let { return it }
    return n.substringBefore('-').substringBefore('_')
}

/**
 * The donor's track: the one picked by hand, else the most like the series memory's, else the
 * first in the order of the languages asked for, else the first one that plays. -1 = none.
 */
internal fun escolherFaixaDoador(faixas: List<FaixaDoador>, faixa: Int, dica: DicaFaixa?, idiomas: String): Int {
    if (faixas.isEmpty()) return -1
    faixas.indexOfFirst { it.ordinal == faixa }.let { if (faixa >= 0 && it >= 0) return it }
    if (dica != null) {
        val lingua = idiomaCurto(dica.idioma)
        val codec = codecCurto(dica.codec)
        var melhor = -1
        var pontos = 0
        for ((i, f) in faixas.withIndex()) {
            if (idiomaCurto(f.idioma) != lingua) continue
            val p = 1 + (if (dica.titulo.isNotEmpty() && f.titulo.take(63) == dica.titulo) 4 else 0) +
                (if (codec.isNotEmpty() && codecCurto(f.codec) == codec) 2 else 0) +
                (if (dica.canais > 0 && f.canais == dica.canais) 1 else 0)
            if (p > pontos) { pontos = p; melhor = i }
        }
        if (melhor >= 0) return melhor
    }
    for (pedido in idiomas.split(',')) {
        val lingua = idiomaCurto(pedido)
        if (lingua.isEmpty()) continue
        faixas.indexOfFirst { idiomaCurto(it.idioma) == lingua }.let { if (it >= 0) return it }
    }
    return 0
}

/** Where the donor's audio exists on the picture's timeline: 0 it plays, -1 before it, 1 after it. */
internal fun cobertura(posMs: Long, offsetMs: Long, duracaoMs: Long, videoMs: Long): Int = when {
    // Half a second of nothing at the very start is a normal sync offset, not a missing scene.
    offsetMs > 500L && posMs < offsetMs -> -1
    // Credits a few seconds longer than the donor's: no switch, no message.
    duracaoMs > 0 && videoMs - (offsetMs + duracaoMs) > 5_000L && posMs >= offsetMs + duracaoMs - 250L -> 1
    else -> 0
}

/**
 * The debrid's placeholder clip in place of a version: under two minutes and under half of what plays.
 * A short episode's own versions are short too. [videoS] 0 = nothing playing to compare with.
 */
internal fun clipeProvisorio(durS: Long, videoS: Long): Boolean =
    durS in 1 until DOADOR_CLIPE_S && (videoS <= 0L || durS < videoS / 2)

/** One donor opened next to a video. The playback thread reads it, the main thread writes offset. */
internal class DoadorAudio(val url: String, offsetMs: Int, private val aoCair: (DoadorAudio) -> Unit) {
    @Volatile var offsetUs = offsetMs * 1000L
    @Volatile var videoFimUs = C.TIME_UNSET
    @Volatile var duracaoUs = C.TIME_UNSET
    @Volatile var bufferFimUs = 0L
    @Volatile var preparado = false
    @Volatile var motivo: String? = null
        private set
    val caiu get() = motivo != null

    fun cair(porque: String) {
        if (motivo != null) return
        motivo = porque
        Log.w(TAG, "o doador saiu: $porque")
        aoCair(this)
    }
}

internal fun motivoDoErro(e: Throwable): String {
    val http = generateSequence(e) { it.cause }
        .filterIsInstance<androidx.media3.datasource.HttpDataSource.InvalidResponseCodeException>().firstOrNull()
    return if (http != null) "HTTP ${http.responseCode}" else e.javaClass.simpleName
}

internal fun fabricaRedeDoador(context: Context, cabecalhos: String): DataSource.Factory {
    val http = DefaultHttpDataSource.Factory().setAllowCrossProtocolRedirects(true)
        .setConnectTimeoutMs(15_000).setReadTimeoutMs(15_000)
    val props = HashMap<String, String>()
    for (linha in cabecalhos.split('\n')) {
        val i = linha.indexOf(':')
        if (i <= 0) continue
        val nome = linha.substring(0, i).trim()
        val valor = linha.substring(i + 1).trim()
        if (nome.isEmpty()) continue
        if (nome.equals("User-Agent", ignoreCase = true)) http.setUserAgent(valor) else props[nome] = valor
    }
    http.setDefaultRequestProperties(props)
    return DefaultDataSource.Factory(context, http)
}

// --- extratores so de audio --------------------------------------------------

/** Audio tracks keep their order in Format.id ([DOADOR_ID] + n), everything else is read and dropped. */
internal class ExtratoresSoAudio(private val aoDuracao: ((Long) -> Unit)? = null,
                                 private val aoFormato: ((Int, Format) -> Unit)? = null) : ExtractorsFactory {
    private val base = DefaultExtractorsFactory()
    override fun createExtractors(): Array<Extractor> = envolver(base.createExtractors())
    override fun createExtractors(uri: Uri, responseHeaders: Map<String, List<String>>): Array<Extractor> =
        envolver(base.createExtractors(uri, responseHeaders))

    private fun envolver(v: Array<Extractor>): Array<Extractor> =
        Array(v.size) { ExtratorSoAudio(v[it], aoDuracao, aoFormato) }
}

private class ExtratorSoAudio(private val e: Extractor, private val aoDuracao: ((Long) -> Unit)?,
                              private val aoFormato: ((Int, Format) -> Unit)?) : Extractor {
    override fun sniff(input: ExtractorInput): Boolean = e.sniff(input)
    override fun getSniffFailureDetails(): List<SniffFailure> = e.sniffFailureDetails
    override fun init(output: ExtractorOutput) = e.init(SaidaSoAudio(output, aoDuracao, aoFormato))
    override fun read(input: ExtractorInput, seekPosition: PositionHolder): Int = e.read(input, seekPosition)
    override fun seek(position: Long, timeUs: Long) = e.seek(position, timeUs)
    override fun release() = e.release()
    override fun getUnderlyingImplementation(): Extractor = e.underlyingImplementation
}

internal class SaidaSoAudio(private val saida: ExtractorOutput, private val aoDuracao: ((Long) -> Unit)?,
                            private val aoFormato: ((Int, Format) -> Unit)?) : ExtractorOutput {
    private val faixas = SparseArray<TrackOutput>()
    private var audios = 0
    override fun track(id: Int, type: Int): TrackOutput {
        faixas[id]?.let { return it }
        val t = if (type == C.TRACK_TYPE_AUDIO) FaixaNumerada(saida.track(id, type), audios++, aoFormato)
                else DiscardingTrackOutput()
        faixas.put(id, t)
        return t
    }
    override fun endTracks() = saida.endTracks()
    // The file's own length: the only one there is when it has no audio track.
    override fun seekMap(seekMap: SeekMap) {
        if (seekMap.durationUs != C.TIME_UNSET) aoDuracao?.invoke(seekMap.durationUs)
        saida.seekMap(seekMap)
    }
}

private class FaixaNumerada(private val t: TrackOutput, private val ordinal: Int,
                            private val aoFormato: ((Int, Format) -> Unit)?) : TrackOutput {
    override fun durationUs(durationUs: Long) = t.durationUs(durationUs)
    override fun format(format: Format) {
        aoFormato?.invoke(ordinal, format)
        t.format(format.buildUpon().setId(DOADOR_ID + ordinal).build())
    }
    override fun sampleData(input: DataReader, length: Int, allowEndOfInput: Boolean, sampleDataPart: Int): Int =
        t.sampleData(input, length, allowEndOfInput, sampleDataPart)
    override fun sampleData(data: ParsableByteArray, length: Int, sampleDataPart: Int) =
        t.sampleData(data, length, sampleDataPart)
    override fun sampleMetadata(timeUs: Long, flags: Int, size: Int, offset: Int, cryptoData: TrackOutput.CryptoData?) =
        t.sampleMetadata(timeUs, flags, size, offset, cryptoData)
}

// --- a fonte -----------------------------------------------------------------

internal class FonteDoador(context: Context, cabecalhos: String, private val d: DoadorAudio) :
    WrappingMediaSource(ProgressiveMediaSource.Factory(fabricaRedeDoador(context, cabecalhos), ExtratoresSoAudio())
        .createMediaSource(MediaItem.fromUri(d.url))) {

    override fun createPeriod(id: MediaSource.MediaPeriodId, allocator: androidx.media3.exoplayer.upstream.Allocator,
                              startPositionUs: Long): MediaPeriod =
        PeriodoDoador(super.createPeriod(id, allocator, (startPositionUs - d.offsetUs).coerceAtLeast(0L)), d)

    override fun releasePeriod(mediaPeriod: MediaPeriod) = super.releasePeriod((mediaPeriod as PeriodoDoador).filho)

    override fun onChildSourceInfoRefreshed(newTimeline: Timeline) {
        if (!newTimeline.isEmpty) {
            val dur = newTimeline.getWindow(0, Timeline.Window()).durationUs
            if (dur != C.TIME_UNSET) d.duracaoUs = dur
        }
        super.onChildSourceInfoRefreshed(newTimeline)
    }
}

internal class PeriodoDoador(val filho: MediaPeriod, private val d: DoadorAudio) : MediaPeriod, MediaPeriod.Callback {
    private var callback: MediaPeriod.Callback? = null
    private var filhoPronto = false
    private var avisou = false
    private var desdeMs = 0L
    // Applied at a (re)selection or a seek only: the samples already handed to
    // the renderer keep the offset they left with.
    private var offsetUs = d.offsetUs

    private fun doFilho(us: Long) = (us - offsetUs).coerceAtLeast(0L)
    private fun fim(us: Long): Boolean { val f = d.videoFimUs; return f != C.TIME_UNSET && f > 0 && us >= f }
    private fun paraFora(us: Long): Long = when {
        d.caiu || us == C.TIME_END_OF_SOURCE || fim(us + offsetUs) -> C.TIME_END_OF_SOURCE
        else -> us + offsetUs
    }

    override fun prepare(callback: MediaPeriod.Callback, positionUs: Long) {
        this.callback = callback
        desdeMs = SystemClock.elapsedRealtime()
        filho.prepare(this, doFilho(positionUs))
    }

    override fun onPrepared(mediaPeriod: MediaPeriod) {
        filhoPronto = true
        d.preparado = true
        pronto()
    }

    // A donor that did not open is a period without tracks: the video goes on.
    private fun pronto() {
        if (avisou) return
        avisou = true
        callback?.onPrepared(this)
    }

    override fun onContinueLoadingRequested(source: MediaPeriod) { callback?.onContinueLoadingRequested(this) }

    override fun maybeThrowPrepareError() {
        if (avisou) return
        try {
            filho.maybeThrowPrepareError()
            if (SystemClock.elapsedRealtime() - desdeMs < DOADOR_ABRIR_MS) return
            d.cair("timeout")
        } catch (e: IOException) { d.cair(motivoDoErro(e)) }
        pronto()
    }

    override fun getTrackGroups(): TrackGroupArray = if (filhoPronto) filho.trackGroups else TrackGroupArray.EMPTY

    override fun selectTracks(selections: Array<out ExoTrackSelection?>, mayRetainStreamFlags: BooleanArray,
                              streams: Array<SampleStream?>, streamResetFlags: BooleanArray, positionUs: Long): Long {
        if (!filhoPronto) return positionUs
        offsetUs = d.offsetUs
        val dele = arrayOfNulls<SampleStream>(streams.size)
        for (i in streams.indices) dele[i] = (streams[i] as Fluxo?)?.s
        val alvo = doFilho(positionUs)
        conferirPosicao(filho.selectTracks(selections, mayRetainStreamFlags, dele, streamResetFlags, alvo), alvo)
        for (i in streams.indices) {
            val s = dele[i]
            if (s == null) streams[i] = null
            else if ((streams[i] as Fluxo?)?.s !== s) streams[i] = Fluxo(s)
        }
        return positionUs
    }

    // A server without Range goes back to 0: the audio of the start over the
    // picture of the middle is worse than the file's own audio.
    private fun conferirPosicao(foi: Long, pedida: Long) { if (foi != pedida) d.cair("not seekable") }

    override fun seekToUs(positionUs: Long): Long {
        if (!filhoPronto) return positionUs
        offsetUs = d.offsetUs
        conferirPosicao(filho.seekToUs(doFilho(positionUs)), doFilho(positionUs))
        return positionUs
    }

    override fun discardBuffer(positionUs: Long, toKeyframe: Boolean) =
        filho.discardBuffer((doFilho(positionUs) - DOADOR_RETEM_US).coerceAtLeast(0L), toKeyframe)

    // Read (that is what clears it in the child), never passed on: the video's clock rules.
    override fun readDiscontinuity(): Long { filho.readDiscontinuity(); return C.TIME_UNSET }

    override fun getAdjustedSeekPositionUs(positionUs: Long, seekParameters: SeekParameters): Long = positionUs
    override fun getBufferedPositionUs(): Long {
        val v = paraFora(filho.bufferedPositionUs)
        d.bufferFimUs = if (v == C.TIME_END_OF_SOURCE) Long.MAX_VALUE else v
        return v
    }
    override fun getNextLoadPositionUs(): Long = paraFora(filho.nextLoadPositionUs)
    override fun isLoading(): Boolean = !d.caiu && filho.isLoading
    override fun reevaluateBuffer(positionUs: Long) = filho.reevaluateBuffer(doFilho(positionUs))
    override fun continueLoading(loadingInfo: LoadingInfo): Boolean {
        if (d.caiu || (filhoPronto && nextLoadPositionUs == C.TIME_END_OF_SOURCE)) return false
        return filho.continueLoading(loadingInfo.buildUpon().setPlaybackPositionUs(doFilho(loadingInfo.playbackPositionUs)).build())
    }

    private inner class Fluxo(val s: SampleStream) : SampleStream {
        override fun isReady(): Boolean = d.caiu || s.isReady
        override fun maybeThrowError() {
            if (d.caiu) return
            try { s.maybeThrowError() } catch (e: IOException) { d.cair(motivoDoErro(e)) }
        }
        override fun skipData(positionUs: Long): Int = if (d.caiu) 0 else s.skipData(doFilho(positionUs))
        override fun readData(formatHolder: FormatHolder, buffer: DecoderInputBuffer, readFlags: Int): Int {
            if (d.caiu) return encerrar(buffer)
            val r = s.readData(formatHolder, buffer, readFlags)
            if (r == C.RESULT_BUFFER_READ && !buffer.isEndOfStream) {
                buffer.timeUs += offsetUs
                if (fim(buffer.timeUs)) return encerrar(buffer)
            } else if (r == C.RESULT_NOTHING_READ && fim(filho.bufferedPositionUs.let {
                    if (it == C.TIME_END_OF_SOURCE) Long.MIN_VALUE else it + offsetUs })) return encerrar(buffer)
            return r
        }
        private fun encerrar(buffer: DecoderInputBuffer): Int {
            buffer.clear()
            buffer.setFlags(C.BUFFER_FLAG_END_OF_STREAM)
            return C.RESULT_BUFFER_READ
        }
    }
}

// --- a escolha da faixa ------------------------------------------------------

/** A selection that only equals one of the same generation: a new offset re-reads the audio, nothing else. */
private class SelecaoDoador(grupo: TrackGroup, indice: Int, private val geracao: Int) : BaseTrackSelection(grupo, indice) {
    override fun getSelectedIndex() = 0
    override fun getSelectionReason() = C.SELECTION_REASON_MANUAL
    override fun getSelectionData(): Any? = null
    override fun updateSelectedTrack(playbackPositionUs: Long, bufferedDurationUs: Long, availableDurationUs: Long,
                                     queue: List<androidx.media3.exoplayer.source.chunk.MediaChunk>,
                                     mediaChunkIterators: Array<out androidx.media3.exoplayer.source.chunk.MediaChunkIterator>) {}
    override fun equals(other: Any?) = super.equals(other) && (other as SelecaoDoador).geracao == geracao
    override fun hashCode() = 31 * super.hashCode() + geracao
}

/** Which of the two files gives the sound. The main thread asks, the playback thread selects. */
internal class EscolhaAudio {
    /** The donor's audio, not the file's. */
    @Volatile var usarDoador = false
    @Volatile var pedido: PedidoDoador? = null
    @Volatile var geracao = 0
    /** Ordinal of the donor's track in use, -1 none. */
    @Volatile var ordinal = -1

    private var alvo: ExoTrackSelection.Definition? = null
    private var alvoRenderer = -1
    private var renderersAudio = IntArray(0)

    fun mapear(m: MappingTrackSelector.MappedTrackInfo) {
        alvo = null; alvoRenderer = -1
        val ped = pedido
        if (!usarDoador || ped == null) return
        val faixas = ArrayList<FaixaDoador>()
        val onde = ArrayList<Triple<Int, TrackGroup, Int>>()
        val audio = ArrayList<Int>()
        for (r in 0 until m.rendererCount) {
            if (m.getRendererType(r) != C.TRACK_TYPE_AUDIO) continue
            audio.add(r)
            val grupos = m.getTrackGroups(r)
            for (g in 0 until grupos.length) for (i in 0 until grupos[g].length) {
                val f = grupos[g].getFormat(i)
                val n = ordinalDoador(f) ?: continue
                if (m.getTrackSupport(r, g, i) != C.FORMAT_HANDLED) continue
                faixas.add(faixaDoador(n, f)); onde.add(Triple(r, grupos[g], i))
            }
        }
        val k = escolherFaixaDoador(faixas, ped.faixa, ped.dica, ped.idiomas)
        ordinal = if (k >= 0) faixas[k].ordinal else -1
        if (k < 0) return
        alvoRenderer = onde[k].first
        alvo = ExoTrackSelection.Definition(onde[k].second, onde[k].third)
        renderersAudio = audio.toIntArray()
    }

    // After the overrides on purpose: the file's own choice stays in the
    // parameters, untouched, for when its audio comes back.
    fun fabricar(base: ExoTrackSelection.Factory, definicoes: Array<out ExoTrackSelection.Definition?>, banda: BandwidthMeter,
                 id: MediaSource.MediaPeriodId, timeline: Timeline): Array<ExoTrackSelection?> {
        val a = alvo ?: return base.createTrackSelections(definicoes, banda, id, timeline)
        val v = Array(definicoes.size) { if (it in renderersAudio) null else definicoes[it] }
        val r = base.createTrackSelections(v, banda, id, timeline)
        r[alvoRenderer] = SelecaoDoador(a.group, a.tracks[0], geracao)
        return r
    }
}

/** Merged ids arrive as "1:nvdoador-0". */
internal fun ordinalDoador(f: Format): Int? {
    val id = f.id ?: return null
    val i = id.indexOf(DOADOR_ID)
    return if (i < 0) null else id.substring(i + DOADOR_ID.length).toIntOrNull()
}
internal fun faixaDoador(ordinal: Int, f: Format) =
    FaixaDoador(ordinal, f.language.orEmpty(), codecCurto(f.sampleMimeType), f.channelCount.coerceAtLeast(0), f.label.orEmpty())

internal open class SeletorPar(context: Context, val escolha: EscolhaAudio) :
    DefaultTrackSelector(context, object : ExoTrackSelection.Factory {
        private val base = AdaptiveTrackSelection.Factory()
        override fun createTrackSelections(definitions: Array<out ExoTrackSelection.Definition?>, bandwidthMeter: BandwidthMeter,
                                           mediaPeriodId: MediaSource.MediaPeriodId, timeline: Timeline): Array<ExoTrackSelection?> =
            escolha.fabricar(base, definitions, bandwidthMeter, mediaPeriodId, timeline)
    }) {
    override fun selectAllTracks(mappedTrackInfo: MappingTrackSelector.MappedTrackInfo, rendererFormatSupports: Array<Array<IntArray>>,
                                 rendererMixedMimeTypeAdaptationSupports: IntArray, params: Parameters): Array<ExoTrackSelection.Definition?> {
        escolha.mapear(mappedTrackInfo)
        // The file's own default is picked among its own tracks only.
        var temDoador = false
        val proprios = Array(rendererFormatSupports.size) { r ->
            val grupos = if (r < mappedTrackInfo.rendererCount) mappedTrackInfo.getTrackGroups(r) else TrackGroupArray.EMPTY
            Array(rendererFormatSupports[r].size) { g ->
                if (g < grupos.length && ordinalDoador(grupos[g].getFormat(0)) != null) {
                    temDoador = true
                    IntArray(rendererFormatSupports[r][g].size) { RendererCapabilities.create(C.FORMAT_UNSUPPORTED_TYPE) }
                } else rendererFormatSupports[r][g]
            }
        }
        return super.selectAllTracks(mappedTrackInfo, if (temDoador) proprios else rendererFormatSupports,
            rendererMixedMimeTypeAdaptationSupports, params)
    }
    /** Selects again now: only the audio stream is made anew when the generation moved. */
    fun refazer() { escolha.geracao++; invalidate() }
}

// --- sonda -------------------------------------------------------------------

/**
 * Reads a version's header: its audio tracks, before anything playing is touched. Blocking.
 * [n] = tracks, -1 = did not open, -3 = the debrid's placeholder clip ([videoS]: see [clipeProvisorio]).
 */
internal class SondaDoador(private val context: Context, private val url: String, private val cab: String, private val videoS: Long) {
    @Volatile var cancelada = false
        private set
    @Volatile var n = -2
        private set
    @Volatile var motivo = ""
        private set
    val faixas = java.util.Collections.synchronizedList(ArrayList<FaixaDoador>())

    fun cancelar() { cancelada = true }

    fun executar() {
        val ini = SystemClock.elapsedRealtime()
        val rede = fabricaRedeDoador(context, cab)
        val mapa = java.util.TreeMap<Int, FaixaDoador>()
        var durS = 0L
        var arquivoUs = 0L
        val e = MediaExtractorCompat(ExtratoresSoAudio({ arquivoUs = it }) { i, f -> synchronized(mapa) { mapa[i] = faixaDoador(i, f) } }) {
            val d = rede.createDataSource()
            object : DataSource by d {
                override fun open(dataSpec: DataSpec): Long { conferir(); return d.open(dataSpec) }
                override fun read(buffer: ByteArray, offset: Int, length: Int): Int { conferir(); return d.read(buffer, offset, length) }
                override fun getResponseHeaders(): Map<String, List<String>> = d.responseHeaders
                private fun conferir() {
                    if (cancelada) throw IOException("canceled")
                    if (SystemClock.elapsedRealtime() - ini > DOADOR_ABRIR_MS) throw IOException("timeout")
                }
            }
        }
        try {
            e.setDataSource(Uri.parse(url), 0L)
            // A placeholder clip is often silent: without a track, only the file tells its length.
            durS = arquivoUs / 1_000_000L
            for (i in 0 until e.trackCount) {
                val m = e.getTrackFormat(i)
                if (m.containsKey(android.media.MediaFormat.KEY_DURATION))
                    durS = maxOf(durS, m.getLong(android.media.MediaFormat.KEY_DURATION) / 1_000_000L)
            }
            synchronized(mapa) { faixas.addAll(mapa.values) }
            if (clipeProvisorio(durS, videoS)) { motivo = DOADOR_NAO_PRONTO; n = -3 }
            else { if (faixas.isEmpty()) motivo = "sem faixa de áudio"; n = faixas.size }
        } catch (t: Throwable) {   // an Error too: C polls until there is a result
            motivo = if (t.message == "timeout") "timeout" else motivoDoErro(t)
            n = -1
        } finally {
            try { e.release() } catch (_: Exception) {}
        }
        Log.i(TAG, "sonda: n=$n, arquivo de $durS s, em ${SystemClock.elapsedRealtime() - ini} ms $motivo")
    }
}
