package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.common.audio.AudioMixingUtil
import androidx.media3.common.audio.AudioProcessor
import androidx.media3.common.audio.BaseAudioProcessor
import androidx.media3.common.audio.ChannelMixingMatrix
import androidx.media3.common.util.UnstableApi
import java.nio.ByteBuffer
import kotlin.math.max

/** Media3 PCM order: LFE is omitted; center and matching surrounds reach both outputs. */
internal object StereoDownmixMatrix {
    fun coefficients(channels: Int): FloatArray {
        require(channels in 1..8)
        if (channels == 1) return floatArrayOf(1f, 1f)
        if (channels == 2) return floatArrayOf(1f, 0f, 0f, 1f)

        val surround = 0.70710677f
        val matrix = FloatArray(channels * 2)
        fun channel(index: Int, left: Float, right: Float) {
            matrix[index * 2] = left
            matrix[index * 2 + 1] = right
        }

        channel(0, 1f, 0f)
        channel(1, 0f, 1f)
        when (channels) {
            3 -> channel(2, surround, surround)
            4 -> {
                channel(2, surround, 0f)
                channel(3, 0f, surround)
            }
            5 -> {
                channel(2, surround, surround)
                channel(3, surround, 0f)
                channel(4, 0f, surround)
            }
            6 -> {
                channel(2, surround, surround)
                channel(4, surround, 0f)
                channel(5, 0f, surround)
            }
            7 -> {
                channel(2, surround, surround)
                channel(4, 0.5f, 0.5f)
                channel(5, surround, 0f)
                channel(6, 0f, surround)
            }
            8 -> {
                channel(2, surround, surround)
                channel(4, surround, 0f)
                channel(5, 0f, surround)
                channel(6, surround, 0f)
                channel(7, 0f, surround)
            }
        }

        var left = 0f
        var right = 0f
        for (index in 0 until channels) {
            left += matrix[index * 2]
            right += matrix[index * 2 + 1]
        }
        val scale = 1f / max(1f, max(left, right))
        return FloatArray(matrix.size) { matrix[it] * scale }
    }
}

/** PCM16 processor with a fixed matrix table for supported channel counts. */
@androidx.annotation.OptIn(UnstableApi::class)
internal class StereoDownmixProcessor : BaseAudioProcessor() {
    private val matrices = Array<ChannelMixingMatrix?>(9) { channels ->
        if (channels == 0) null
        else ChannelMixingMatrix(channels, 2, StereoDownmixMatrix.coefficients(channels))
    }

    override fun onConfigure(inputAudioFormat: AudioProcessor.AudioFormat): AudioProcessor.AudioFormat {
        if (inputAudioFormat.encoding != C.ENCODING_PCM_16BIT || inputAudioFormat.channelCount !in 1..8) {
            throw AudioProcessor.UnhandledAudioFormatException(inputAudioFormat)
        }
        val matrix = checkNotNull(matrices[inputAudioFormat.channelCount])
        return if (matrix.isIdentity) AudioProcessor.AudioFormat.NOT_SET
        else AudioProcessor.AudioFormat(inputAudioFormat.sampleRate, 2, C.ENCODING_PCM_16BIT)
    }

    override fun queueInput(inputBuffer: ByteBuffer) {
        val frames = inputBuffer.remaining() / inputAudioFormat.bytesPerFrame
        val output = replaceOutputBuffer(frames * outputAudioFormat.bytesPerFrame)
        AudioMixingUtil.mix(
            inputBuffer,
            inputAudioFormat,
            output,
            outputAudioFormat,
            checkNotNull(matrices[inputAudioFormat.channelCount]),
            frames,
            false,
            true,
        )
        output.flip()
    }
}

@androidx.annotation.OptIn(UnstableApi::class)
internal fun stereoDownmixProcessor() = StereoDownmixProcessor()
