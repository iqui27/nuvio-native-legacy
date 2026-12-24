@file:OptIn(androidx.media3.common.util.UnstableApi::class)

package space.nuvio.nativelegacy

import android.content.Context
import android.net.Uri
import android.os.Process
import android.os.SystemClock
import android.util.Log
import androidx.media3.common.C
import androidx.media3.common.Format
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.exoplayer.MediaExtractorCompat
import androidx.media3.exoplayer.mediacodec.MediaCodecUtil
import java.io.IOException
import java.nio.ByteBuffer
import java.util.concurrent.atomic.AtomicLong
import kotlin.math.abs
import space.nuvio.nativelegacy.audiosync.AnalisadorPcm
import space.nuvio.nativelegacy.audiosync.AudioSyncDecoder
import space.nuvio.nativelegacy.audiosync.Compasso

/**
 * Which track of each file to compare: a language both have (the same voices), the ones that play
 * first, then any other; else what plays in each.
 */
internal fun parParaCasar(proprias: List<FaixaDoador>, doador: List<FaixaDoador>, tocaPropria: Int, tocaDoador: Int): Pair<Int, Int> {
    val a = proprias.getOrNull(tocaPropria) ?: proprias.firstOrNull() ?: return -1 to -1
    val b = doador.getOrNull(tocaDoador) ?: doador.firstOrNull() ?: return -1 to -1
    fun igual(v: List<FaixaDoador>, f: FaixaDoador) =
        if (idiomaCurto(f.idioma).isEmpty()) -1 else v.indexOfFirst { idiomaCurto(it.idioma) == idiomaCurto(f.idioma) }
    val ia = proprias.indexOf(a); val ib = doador.indexOf(b)
    igual(doador, a).let { if (it >= 0) return ia to it }
    igual(proprias, b).let { if (it >= 0) return it to ib }
    for ((i, f) in proprias.withIndex()) igual(doador, f).let { if (it >= 0) return i to it }
    return ia to ib
}

/**
 * [MediaExtractorCompat]'s own track list, in the order it is built: each audio track as its first
 * format arrives, and right after an Atmos (E-AC-3 JOC) one a second entry that plays it as plain
 * E-AC-3. The place in that list is not the place in the file.
 */
internal class PistasDoExtrator {
    private val ordinais = ArrayList<Int>()
    fun chegou(ordinal: Int, f: Format) {
        if (ordinal in ordinais) return
        ordinais.add(ordinal)
        if (MediaCodecUtil.getAlternativeCodecMimeType(f) != null) ordinais.add(ordinal)
    }
    /** Where the file's audio track [ordinal] is in the extractor's list, -1 none. */
    fun lugar(ordinal: Int): Int = ordinais.indexOf(ordinal)
}

/**
 * "Match automatically": the same stretch of both files' audio, over connections of its own next to
 * the player's, compared by src/dts/dts_match.inc (the matcher of the LG and Samsung players). It
 * looks near the offset in force, then where the two lengths point to, then a minute to each side.
 * The reading is spread over [ALVO_MS] ([Compasso]): flat out, the film's 4K mux and a decoder in the
 * system's codec service (above the interface in priority) took its frames.
 * Blocking: one background thread. [resultado] = "ok;ms;how;hint ms;too heavy;place ms;percent;...".
 */
internal class CasadorAudio(
    private val context: Context,
    private val url: String, private val cab: String, private val faixa: Int,
    private val urlDoador: String, private val cabDoador: String, private val faixaDoador: Int,
    private val posMs: Long, private val offsetMs: Int, private val dicaMs: Int,
) {
    @Volatile private var cancelado = false
    fun cancelar() { cancelado = true }
    private lateinit var compasso: Compasso

    fun executar(): String = synchronized(UM_POR_VEZ) {
        Process.setThreadPriority(Process.THREAD_PRIORITY_BACKGROUND)
        val ini = SystemClock.elapsedRealtime()
        compasso = Compasso(ALVO_MS, SystemClock::elapsedRealtime, SystemClock::sleep)
        var melhor = VAZIO
        var pesado = 0
        try {
            Leitor(url, cab).use { video ->
                Leitor(urlDoador, cabDoador).use { outro ->
                    val (a, b) = parParaCasar(video.faixas, outro.faixas, faixa, faixaDoador)
                    if (a < 0 || b < 0) throw IOException("no audio track")
                    val t0 = maxOf(0L, posMs - 2_000L)
                    val tentativas = ArrayList<Triple<Int, Int, Int>>()          // centre ms, radius ms, how
                    tentativas.add(Triple(offsetMs, 10_000, 1))
                    if (abs(dicaMs - offsetMs) > 8_000 && abs(dicaMs) <= 900_000) tentativas.add(Triple(dicaMs, 10_000, 2))
                    tentativas.add(Triple(offsetMs, 60_000, 3))
                    compasso.planejar((JANELA_MS + tentativas.sumOf { JANELA_MS + 2L * it.second }) * 1000L)
                    val inicio = video.ler(0, a, t0, JANELA_MS)
                    if (inicio < 0) throw IOException("nothing read of this file")
                    var porMs = 0.0
                    for ((centro, raio, como) in tentativas) {
                        if (cancelado) return VAZIO
                        val de = t0 - centro - raio
                        val dura = JANELA_MS + 2L * raio
                        if (porMs * dura > PESADO_BYTES) { pesado = 1; break }
                        val antes = outro.bytes.get()
                        val t0d = outro.ler(1, b, maxOf(0L, de), dura + minOf(0L, de))
                        if (t0d < 0) continue
                        porMs = maxOf(porMs, (outro.bytes.get() - antes).toDouble() / dura)
                        val r = NvPlayer.nativeCasar(inicio / 1e6, t0d / 1e6, centro / 1e3, raio / 1e3)
                        Log.i(TAG, "casar: centro $centro ms, raio $raio ms: $r")
                        val p = r.split(';')
                        if (p.size < 2) continue
                        val linha = "${p[0]};${p[1]};$como;$dicaMs;0" + p.drop(2).joinToString("") { ";$it" }
                        if (p[0] == "1") { melhor = linha; break }
                        if (melhor == VAZIO) melhor = linha
                    }
                }
            }
        } catch (t: Throwable) {
            Log.w(TAG, "casar: ${if (cancelado) "cancelado" else motivoDoErro(t)}")
        }
        Log.i(TAG, "casar: $melhor em ${SystemClock.elapsedRealtime() - ini} ms")
        if (pesado != 0 && !melhor.startsWith("1")) melhor.split(';').toMutableList().also { it[4] = "1" }.joinToString(";") else melhor
    }

    /** One file open for its audio alone. */
    private inner class Leitor(url: String, cab: String) : AutoCloseable {
        val bytes = AtomicLong()
        val faixas: List<FaixaDoador>
        private val formatos = java.util.TreeMap<Int, Format>()
        private val pistas = PistasDoExtrator()
        private val e: MediaExtractorCompat
        private var amostra = ByteBuffer.allocate(64 * 1024)
        private var prazo = SystemClock.elapsedRealtime() + DOADOR_ABRIR_MS

        init {
            val rede = fabricaRedeDoador(context, cab)
            e = MediaExtractorCompat(ExtratoresSoAudio { i, f -> synchronized(formatos) { formatos[i] = f; pistas.chegou(i, f) } }) {
                val d = rede.createDataSource()
                object : DataSource by d {
                    override fun open(dataSpec: DataSpec): Long { conferir(); return d.open(dataSpec) }
                    override fun read(buffer: ByteArray, offset: Int, length: Int): Int {
                        conferir()
                        return d.read(buffer, offset, length).also { if (it > 0) bytes.addAndGet(it.toLong()) }
                    }
                    override fun getResponseHeaders(): Map<String, List<String>> = d.responseHeaders
                }
            }
            try { e.setDataSource(Uri.parse(url), 0L) } catch (t: Throwable) { e.release(); throw t }
            faixas = synchronized(formatos) { formatos.map { faixaDoador(it.key, it.value) } }
        }

        private fun conferir() {
            if (cancelado) throw IOException("canceled")
            if (SystemClock.elapsedRealtime() > prazo) throw IOException("timeout")
        }

        /** Decodes [duraMs] of track [n] into the matcher's side [lado]; the time (us) of its first sample, -1 none. */
        fun ler(lado: Int, n: Int, deMs: Long, duraMs: Long): Long {
            if (duraMs < 5_000L) return -1L
            val formato = synchronized(formatos) { formatos[faixas[n].ordinal] } ?: return -1L
            val pista = synchronized(formatos) { pistas.lugar(faixas[n].ordinal) }
            prazo = SystemClock.elapsedRealtime() + LER_MS
            for (i in 0 until e.trackCount) if (i == pista) e.selectTrack(i) else e.unselectTrack(i)
            e.seekTo(deMs * 1000L, MediaExtractorCompat.SEEK_TO_PREVIOUS_SYNC)
            val primeiro = e.sampleTime
            if (primeiro < 0 || abs(primeiro / 1000L - deMs) > 30_000L) return -1L
            val fimUs = (deMs + duraMs) * 1000L
            val curva = Curva(lado, (duraMs / 10L).toInt() + 200)
            var surdo = false
            val dec = AudioSyncDecoder(curva, curva) { surdo = true }
            compasso.trecho()
            try {
                while (!surdo) {
                    conferir()
                    val t = e.sampleTime
                    if (t < 0 || t >= fimUs) break
                    prazo += compasso.passo(t)   // the limit is for the reading, not for its rests
                    val tam = e.sampleSize.toInt()
                    if (tam > amostra.capacity()) amostra = ByteBuffer.allocate(tam)
                    amostra.clear()
                    val lidos = e.readSampleData(amostra, 0)
                    dec.awaitBacklog(FILA_MAX, 5_000L)
                    if (lidos > 0 && !dec.offer(formato, t, amostra.array(), 0, lidos)) {
                        // The decoder is behind the network: wait for it, never lose a sample.
                        dec.awaitDrained(5_000L)
                        dec.offer(formato, t, amostra.array(), 0, lidos)
                    }
                    if (!e.advance()) break
                }
                dec.awaitDrained(20_000L)
                SystemClock.sleep(150)   // the last access unit is still being decoded
            } finally {
                dec.release()
                curva.fechar()
            }
            return if (surdo) -1L else curva.inicioUs
        }

        override fun close() { try { e.release() } catch (_: Exception) {} }
    }

    /** Mono PCM to the native envelope; a hole in the file becomes silence, so the time line holds. */
    private class Curva(private val lado: Int, private val max: Int) : AnalisadorPcm {
        @Volatile var inicioUs = -1L
            private set
        private var feitas = 0L
        private var taxa = 0
        private var fechada = false

        override fun reset() {}

        override fun accept(samples: FloatArray, count: Int, sampleRate: Int, timeUs: Long) {
            synchronized(this) {
                if (fechada || count <= 0 || sampleRate <= 0) return
                if (taxa == 0) {
                    taxa = sampleRate
                    if (NvPlayer.nativeCasarAbrir(lado, sampleRate, max) == 0) { fechada = true; return }
                    inicioUs = timeUs
                }
                if (sampleRate != taxa) return
                val falta = (timeUs - inicioUs) * taxa / C.MICROS_PER_SECOND - feitas
                if (falta > taxa / 20 && falta < taxa * 10L) {
                    val zeros = FloatArray(falta.toInt())
                    NvPlayer.nativeCasarMono(lado, zeros, zeros.size)
                    feitas += falta
                }
                NvPlayer.nativeCasarMono(lado, samples, count)
                feitas += count
            }
        }

        fun fechar() { synchronized(this) { fechada = true } }
    }

    companion object {
        private const val TAG = "NvDoador"
        private const val JANELA_MS = 40_000L
        private const val LER_MS = 90_000L
        /** What the whole match may take while the network keeps up. */
        private const val ALVO_MS = 130_000L
        /** Samples read ahead of the decoder. */
        private const val FILA_MAX = 32
        private const val PESADO_BYTES = 400.0 * 1024 * 1024
        private const val VAZIO = "0;0;0;0;0"
        private val UM_POR_VEZ = Any()
    }
}
