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
        // AudioProcessor receives a channel count, not the input channel mask. Only
        // the standard 5.1/7.1 orders are safe to infer from that count; ambiguous
        // layouts such as 4.0 versus quad must pass through unchanged.
        require(channels == 6 || channels == 8)

        val surround = 0.70710677f
        val matrix = FloatArray(channels * 2)
        fun channel(index: Int, left: Float, right: Float) {
            matrix[index * 2] = left
            matrix[index * 2 + 1] = right
        }

        channel(0, 1f, 0f)
        channel(1, 0f, 1f)
        channel(2, surround, surround)
        if (channels == 6) {
            channel(4, surround, 0f)
            channel(5, 0f, surround)
        } else {
            channel(4, surround, 0f)
            channel(5, 0f, surround)
            channel(6, surround, 0f)
            channel(7, 0f, surround)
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

/** PCM16 processor with fixed matrices only where the channel order is unambiguous enough. */
@androidx.annotation.OptIn(UnstableApi::class)
internal class StereoDownmixProcessor : BaseAudioProcessor() {
    private val matrices = mapOf(
        6 to ChannelMixingMatrix(6, 2, StereoDownmixMatrix.coefficients(6)),
        8 to ChannelMixingMatrix(8, 2, StereoDownmixMatrix.coefficients(8)),
    )

    override fun onConfigure(inputAudioFormat: AudioProcessor.AudioFormat): AudioProcessor.AudioFormat {
        val matrix = if (inputAudioFormat.encoding == C.ENCODING_PCM_16BIT)
            matrices[inputAudioFormat.channelCount]
        else null
        return if (matrix == null || matrix.isIdentity) AudioProcessor.AudioFormat.NOT_SET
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
