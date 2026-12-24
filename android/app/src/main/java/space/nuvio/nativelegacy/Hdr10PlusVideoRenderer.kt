package space.nuvio.nativelegacy

import android.util.Log
import androidx.media3.common.MimeTypes
import androidx.media3.common.util.UnstableApi
import androidx.media3.decoder.DecoderInputBuffer
import androidx.media3.exoplayer.ExoPlaybackException
import androidx.media3.exoplayer.video.MediaCodecVideoRenderer

/** Media3 video renderer with the device-local HDR10+ metadata strip (#605). */
@UnstableApi
class Hdr10PlusVideoRenderer(
    builder: MediaCodecVideoRenderer.Builder,
    private val stripEnabled: () -> Boolean,
) : MediaCodecVideoRenderer(builder) {
    private var strippedMessages = 0
    private var logged = false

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
}
