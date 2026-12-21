package space.nuvio.nativelegacy

import android.util.Log
import androidx.media3.common.MimeTypes
import androidx.media3.common.util.UnstableApi
import androidx.media3.decoder.DecoderInputBuffer
import androidx.media3.exoplayer.ExoPlaybackException
import androidx.media3.exoplayer.mediacodec.MediaCodecAdapter
import androidx.media3.exoplayer.video.MediaCodecVideoRenderer
import java.nio.ByteBuffer
import kotlin.math.roundToLong

internal object AudioVideoSyncOffset {
    // Positive audio delay means sound lags the picture. The Media3 video
    // release clock is media-time based, so scale the wall-clock delay by the
    // playback speed before shifting the position used only for frame release.
    fun positionUs(positionUs: Long, delayMs: Int, playbackSpeed: Float): Long {
        if (delayMs == 0) return positionUs
        val speed = if (playbackSpeed > 0f) playbackSpeed else 1f
        return positionUs + (delayMs * 1000.0 * speed).roundToLong()
    }

    // O experimento desloca a liberacao de quadros no renderer; no dreno de
    // fim de stream a posicao continua avancando enquanto os ultimos quadros
    // saem e o progresso reportado passava da duracao. Com duracao conhecida
    // e ajuste ativo o progresso de UI nunca excede a duracao; ao vivo e
    // duracao desconhecida nunca sao tocados, e sem ajuste o valor e o
    // original — o comportamento fora do experimento fica bit a bit igual.
    fun posicaoUiSincronizada(posicaoMs: Long, duracaoMs: Long, aoVivo: Boolean,
                              experimento: Boolean, atrasoMs: Int): Long {
        if (!experimento || atrasoMs == 0 || aoVivo) return posicaoMs
        if (duracaoMs == androidx.media3.common.C.TIME_UNSET || duracaoMs <= 0) return posicaoMs
        return posicaoMs.coerceAtMost(duracaoMs)
    }
}

/** Media3 video renderer with the device-local HDR10+ metadata strip (#605). */
@UnstableApi
class Hdr10PlusVideoRenderer(
    builder: MediaCodecVideoRenderer.Builder,
    private val stripEnabled: () -> Boolean,
) : MediaCodecVideoRenderer(builder) {
    private var strippedMessages = 0
    private var logged = false

    private val syncExperiment = BuildConfig.NUVIO_AUDIO_DELAY_EXPERIMENT

    @Throws(ExoPlaybackException::class)
    override fun onQueueInputBuffer(buffer: DecoderInputBuffer) {
        val data = buffer.data
        val format = getCodecInputFormat()
        val mime = format?.sampleMimeType
        if (data != null && !buffer.isEncrypted() &&
            (mime == MimeTypes.VIDEO_H265 || mime == MimeTypes.VIDEO_DOLBY_VISION) && stripEnabled()) {
            val n = Hdr10PlusHevc.stripInPlace(data, Hdr10PlusHevc.nalLengthSize(format))
            if (n > 0) {
                strippedMessages += n
                if (!logged) {
                    logged = true
                    Log.i("NvPlayer", "[hdr10+] dynamic T.35 SEI neutralized in HEVC/DV renderer input (messages=$strippedMessages)")
                }
            }
        }
        super.onQueueInputBuffer(buffer)
    }

    @Throws(ExoPlaybackException::class)
    override fun processOutputBuffer(
        positionUs: Long,
        elapsedRealtimeUs: Long,
        codec: MediaCodecAdapter?,
        buffer: ByteBuffer?,
        bufferIndex: Int,
        bufferFlags: Int,
        sampleCount: Int,
        bufferPresentationTimeUs: Long,
        isDecodeOnlyBuffer: Boolean,
        isLastBuffer: Boolean,
        format: androidx.media3.common.Format,
    ): Boolean {
        if (!syncExperiment) {
            return super.processOutputBuffer(
                positionUs,
                elapsedRealtimeUs,
                codec,
                buffer,
                bufferIndex,
                bufferFlags,
                sampleCount,
                bufferPresentationTimeUs,
                isDecodeOnlyBuffer,
                isLastBuffer,
                format,
            )
        }
        val delayMs = NvPlayer.nativeAudioAtrasoMs()
        val posicaoQuadro = AudioVideoSyncOffset.positionUs(positionUs, delayMs, playbackSpeed)
        return super.processOutputBuffer(
            posicaoQuadro,
            elapsedRealtimeUs,
            codec,
            buffer,
            bufferIndex,
            bufferFlags,
            sampleCount,
            bufferPresentationTimeUs,
            isDecodeOnlyBuffer,
            isLastBuffer,
            format,
        )
    }
}
