package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.common.audio.AudioProcessor
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.nio.ByteBuffer
import java.nio.ByteOrder

@androidx.annotation.OptIn(androidx.media3.common.util.UnstableApi::class)
class StereoDownmixTest {
    private fun mix(vararg input: Short): ShortArray {
        val processor = stereoDownmixProcessor()
        val format = processor.configure(
            AudioProcessor.AudioFormat(48_000, input.size, C.ENCODING_PCM_16BIT),
        )
        assertEquals(2, format.channelCount)
        assertEquals(48_000, format.sampleRate)
        processor.flush()

        val source = ByteBuffer.allocateDirect(input.size * 2).order(ByteOrder.nativeOrder())
        input.forEach { source.putShort(it) }
        source.flip()
        processor.queueInput(source)
        val output = processor.output.order(ByteOrder.nativeOrder())
        assertEquals(0, source.remaining())
        assertEquals(4, output.remaining())
        return shortArrayOf(output.short, output.short)
    }

    @Test fun fivePointOneDialogueIsAudibleOnBothStereoChannels() {
        val result = mix(0, 0, 10_000, 0, 0, 0)
        assertTrue(result[0] > 2_000)
        assertEquals(result[0], result[1])
    }

    @Test fun fivePointOneSurroundsStayOnTheirOwnSide() {
        val left = mix(0, 0, 0, 0, 10_000, 0)
        assertTrue(left[0] > 2_000)
        assertEquals(0, left[1].toInt())

        val right = mix(0, 0, 0, 0, 0, 10_000)
        assertEquals(0, right[0].toInt())
        assertTrue(right[1] > 2_000)
    }

    @Test fun sevenPointOneSideChannelsAndDialogueAreRetained() {
        val side = mix(0, 0, 0, 0, 0, 0, 10_000, 0)
        assertTrue(side[0] > 1_000)
        assertEquals(0, side[1].toInt())

        val center = mix(0, 0, 10_000, 0, 0, 0, 0, 0)
        assertTrue(center[0] > 1_000)
        assertEquals(center[0], center[1])
    }

    @Test fun lfeIsNotMistakenForDialogue() {
        assertArrayEquals(shortArrayOf(0, 0), mix(0, 0, 0, 10_000, 0, 0))
    }

    @Test fun standardSurroundLayoutsHaveHeadroom() {
        for (channels in listOf(6, 8)) {
            val coefficients = StereoDownmixMatrix.coefficients(channels)
            for (side in 0..1) {
                var total = 0f
                for (channel in 0 until channels) {
                    val coefficient = coefficients[channel * 2 + side]
                    assertTrue(coefficient >= 0f)
                    total += coefficient
                }
                assertTrue(total <= 1.000001f)
            }
        }
    }

    @Test fun ambiguousOrUnsupportedLayoutsPassThroughWithoutFailingPlayback() {
        for (channels in listOf(1, 2, 3, 4, 5, 7, 9)) {
            val processor = stereoDownmixProcessor()
            assertEquals(
                AudioProcessor.AudioFormat.NOT_SET,
                processor.configure(AudioProcessor.AudioFormat(48_000, channels, C.ENCODING_PCM_16BIT)),
            )
            assertFalse(processor.isActive)
        }
    }

    @Test fun nonPcm16PassesThroughWithoutFailingPlayback() {
        val processor = stereoDownmixProcessor()
        assertEquals(
            AudioProcessor.AudioFormat.NOT_SET,
            processor.configure(AudioProcessor.AudioFormat(48_000, 6, C.ENCODING_PCM_FLOAT)),
        )
        assertFalse(processor.isActive)
    }

    @Test fun fullScaleSurroundDoesNotWrapOrClip() {
        val positive = mix(32767, 32767, 32767, 32767, 32767, 32767)
        assertTrue(positive.all { it > 32_000 })

        val negative = mix(-32768, -32768, -32768, -32768, -32768, -32768)
        assertTrue(negative.all { it < -32_000 })
    }
}
