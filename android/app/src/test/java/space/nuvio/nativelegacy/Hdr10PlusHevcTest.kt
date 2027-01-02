package space.nuvio.nativelegacy

import org.junit.Assert.*
import org.junit.Test
import java.nio.ByteBuffer
import androidx.media3.common.Format

class Hdr10PlusHevcTest {
    private val hdr10p = byteArrayOf(0xB5.toByte(), 0, 0x3C, 0, 1, 4, 1, 0xAA.toByte(), 0xBB.toByte())
    private val otherT35 = byteArrayOf(0xB5.toByte(), 0, 0x3B, 0, 1, 4, 0xAA.toByte())
    private val cll = byteArrayOf(3, 0xE8.toByte(), 0, 100)

    private fun sei(payloadType: Int, payload: ByteArray, nalType: Int = 39): ByteArray {
        assertTrue(payload.size < 255)
        return byteArrayOf((nalType shl 1).toByte(), 1, payloadType.toByte(), payload.size.toByte()) + payload + byteArrayOf(0x80.toByte())
    }

    private fun annexB(nal: ByteArray, prefix4: Boolean = true): ByteArray =
        (if (prefix4) byteArrayOf(0, 0, 0, 1) else byteArrayOf(0, 0, 1)) + nal

    private fun lengthPrefixed(vararg nals: ByteArray): ByteArray {
        var out = byteArrayOf()
        for (nal in nals) {
            val n = nal.size
            out += byteArrayOf((n ushr 24).toByte(), (n ushr 16).toByte(), (n ushr 8).toByte(), n.toByte()) + nal
        }
        return out
    }

    @Test fun masksOnlyHdr10PlusT35InAnnexBAndKeepsLength() {
        val nal = sei(4, hdr10p)
        val bytes = annexB(nal) + annexB(byteArrayOf(0x26, 1, 0x11, 0x22))
        val originalSize = bytes.size
        val buffer = ByteBuffer.wrap(bytes)
        assertEquals(1, Hdr10PlusHevc.stripInPlace(buffer))
        assertEquals(originalSize, bytes.size)
        assertEquals(0xFE.toByte(), bytes[6])       // T.35 payload_type became unspecified
        assertEquals(0xB5.toByte(), bytes[8])       // country/provider bytes are untouched
    }

    @Test fun keepsStaticHdr10AndOtherT35Users() {
        val hdr = sei(4, hdr10p)
        val other = sei(4, otherT35)
        val static = sei(144, cll)
        val bytes = annexB(hdr + other + static)
        assertEquals(1, Hdr10PlusHevc.stripInPlace(ByteBuffer.wrap(bytes)))
        assertEquals(0xFE.toByte(), bytes[6])
        assertEquals(4, bytes[20].toInt() and 0xff)          // other T.35 payload type untouched
        assertEquals(144, bytes[32].toInt() and 0xff)        // static HDR10 payload type untouched
        assertEquals(0x3B.toByte(), bytes[24])               // other provider untouched
    }

    @Test fun handlesExtendedT35CountryCodeAndSuffixSei() {
        val extended = byteArrayOf(0xB5.toByte(), 0xFF.toByte(), 7, 0, 0x3C, 0, 1, 4, 1)
        val suffix = sei(4, extended, nalType = 40)
        val bytes = annexB(byteArrayOf(0x26, 1, 0x11, 0x22)) + annexB(suffix)
        assertEquals(1, Hdr10PlusHevc.stripInPlace(ByteBuffer.wrap(bytes)))
        assertEquals(0xFE.toByte(), bytes[4 + 4 + 4 + 2])   // vcl start+data, suffix start, nal header
    }

    @Test fun handlesLengthPrefixedHevcWithoutChangingPacketSize() {
        val nal = sei(4, hdr10p)
        val bytes = lengthPrefixed(nal)
        val original = bytes.copyOf()
        assertEquals(1, Hdr10PlusHevc.stripInPlace(ByteBuffer.wrap(bytes), preferredLengthSize = 4))
        assertEquals(original.size, bytes.size)
        assertEquals(0xFE.toByte(), bytes[6])
        original[6] = 0xFE.toByte()
        assertArrayEquals(original, bytes)
    }

    @Test fun skipsEmulationPreventionWhenMatchingProviderCode() {
        // Put an emulation-prevention byte inside a long payload before bytes that
        // would otherwise line up as a false provider match after RBSP removal.
        val payload = byteArrayOf(0xB5.toByte(), 0, 0x3C, 0, 0, 3, 1, 9, 8)
        val bytes = annexB(sei(4, payload))
        assertEquals(1, Hdr10PlusHevc.stripInPlace(ByteBuffer.wrap(bytes)))
        assertEquals(0xFE.toByte(), bytes[6])
        assertEquals(3, bytes[13].toInt())   // encoded bitstream bytes themselves are preserved
    }

    @Test fun readsHevcLengthSizeFromHvcC() {
        val hvcc = ByteArray(23)
        hvcc[0] = 1
        hvcc[21] = 2   // lengthSizeMinusOne: three-byte NAL lengths
        val format = Format.Builder().setInitializationData(listOf(hvcc)).build()
        assertEquals(3, Hdr10PlusHevc.nalLengthSize(format))
    }

    @Test fun lengthPrefixedNalOf256BytesIsNotMistakenForAnnexB() {
        val vcl = ByteArray(256)
        vcl[0] = (20 shl 1).toByte(); vcl[1] = 1
        val packet = ByteBuffer.wrap(lengthPrefixed(vcl, sei(4, hdr10p)))
        assertEquals(1, Hdr10PlusHevc.stripInPlace(packet, 4))
        assertEquals(0xFE, packet.get(packet.position() + 4 + vcl.size + 4 + 2).toInt() and 0xff)
    }

    @Test fun malformedOrNonHevcLengthInputIsUntouched() {
        val malformed = byteArrayOf(0, 0, 0, 20, 0x4e, 1, 4, 9, 0xB5.toByte())
        val copy = malformed.copyOf()
        assertEquals(0, Hdr10PlusHevc.stripInPlace(ByteBuffer.wrap(malformed), preferredLengthSize = 4))
        assertArrayEquals(copy, malformed)

        val junk = byteArrayOf(1, 2, 3, 4, 5, 6, 7, 8)
        assertEquals(0, Hdr10PlusHevc.stripInPlace(ByteBuffer.wrap(junk)))
    }
}
