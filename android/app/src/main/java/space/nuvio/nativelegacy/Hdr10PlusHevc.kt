package space.nuvio.nativelegacy

import androidx.media3.common.Format
import java.nio.ByteBuffer

/**
 * SMPTE ST 2094-40 (HDR10+) lives in user_data_registered_itu_t_t35 SEI
 * messages. The renderer cannot drop bytes from a codec input buffer, so the
 * payload type of only the HDR10+ message is rewritten in place to the
 * unspecified/reserved type 254. Static HDR10 metadata and other T.35 users
 * (including Dolby Vision metadata) keep their exact bytes.
 */
object Hdr10PlusHevc {
    private const val SEI_PREFIX = 39
    private const val SEI_SUFFIX = 40
    private const val SEI_T35 = 4
    private const val SEI_UNSPECIFIED = 254

    /** hvcC lengthSizeMinusOne + 1, or 4 when the container did not say. */
    fun nalLengthSize(format: Format?): Int {
        val init = format?.initializationData ?: return 4
        for (data in init) {
            if (data.size > 22 && (data[0].toInt() and 0xff) == 1) {
                return ((data[21].toInt() and 0x03) + 1).coerceIn(1, 4)
            }
        }
        return 4
    }

    /** Returns the number of HDR10+ SEI messages neutralized. */
    fun stripInPlace(buffer: ByteBuffer, preferredLengthSize: Int = 4): Int {
        if (buffer.isReadOnly || buffer.limit() - buffer.position() < 6) return 0
        val preferred = preferredLengthSize.coerceIn(1, 4)
        // A 256-byte length prefix starts with 00 00 01 and can impersonate an
        // Annex-B start code; the container's hvcC framing wins first.
        if (validLengthPrefixed(buffer, preferred)) return stripLengthPrefixed(buffer, preferred)
        if (startCodeAt(buffer, buffer.position()) > 0) return stripAnnexB(buffer)
        for (size in linkedSetOf(4, 2, 1)) if (validLengthPrefixed(buffer, size)) return stripLengthPrefixed(buffer, size)
        return 0
    }

    private fun byteAt(buffer: ByteBuffer, at: Int): Int = buffer.get(at).toInt() and 0xff

    private fun startCodeAt(buffer: ByteBuffer, at: Int): Int {
        val limit = buffer.limit()
        if (at + 2 >= limit || byteAt(buffer, at) != 0 || byteAt(buffer, at + 1) != 0) return 0
        if (byteAt(buffer, at + 2) == 1) return 3
        if (at + 3 < limit && byteAt(buffer, at + 2) == 0 && byteAt(buffer, at + 3) == 1) return 4
        return 0
    }

    /** Encodes a found start code as index in the low bits and prefix length in the high bits. */
    private fun findStartCode(buffer: ByteBuffer, offset: Int): Long {
        val limit = buffer.limit()
        var at = offset
        while (at + 2 < limit) {
            val prefix = startCodeAt(buffer, at)
            if (prefix != 0) return (prefix.toLong() shl 32) or at.toLong()
            at++
        }
        return -1L
    }

    private fun stripAnnexB(buffer: ByteBuffer): Int {
        var removed = 0
        var search = buffer.position()
        while (search < buffer.limit()) {
            val found = findStartCode(buffer, search)
            if (found < 0) break
            val start = found.toInt()
            val prefix = (found ushr 32).toInt()
            val nal = start + prefix
            if (nal + 1 >= buffer.limit()) break
            val nextFound = findStartCode(buffer, nal + 2)
            val end = if (nextFound >= 0) nextFound.toInt() else buffer.limit()
            val type = (byteAt(buffer, nal) ushr 1) and 0x3f
            if ((type == SEI_PREFIX || type == SEI_SUFFIX) && end - nal >= 3) {
                removed += stripSeiNal(buffer, nal + 2, end)
            }
            if (nextFound < 0) break
            search = if (nextFound.toInt() > search) nextFound.toInt() else nal + 2
        }
        return removed
    }

    private fun unsignedLength(buffer: ByteBuffer, at: Int, bytes: Int): Long {
        var value = 0L
        for (i in 0 until bytes) value = (value shl 8) or byteAt(buffer, at + i).toLong()
        return value
    }

    private fun validLengthPrefixed(buffer: ByteBuffer, lengthSize: Int): Boolean {
        var pos = buffer.position()
        val end = buffer.limit()
        var count = 0
        while (pos < end) {
            if (pos + lengthSize + 2 > end) return false
            val n = unsignedLength(buffer, pos, lengthSize)
            if (n < 2 || n > (end - pos - lengthSize).toLong()) return false
            val h0 = byteAt(buffer, pos + lengthSize)
            val h1 = byteAt(buffer, pos + lengthSize + 1)
            if ((h0 and 0x80) != 0 || (h1 and 0x07) == 0) return false
            pos += lengthSize + n.toInt()
            count++
        }
        return count > 0 && pos == end
    }

    private fun stripLengthPrefixed(buffer: ByteBuffer, lengthSize: Int): Int {
        var pos = buffer.position()
        val end = buffer.limit()
        var removed = 0
        while (pos < end) {
            val n = unsignedLength(buffer, pos, lengthSize).toInt()
            val nal = pos + lengthSize
            val type = (byteAt(buffer, nal) ushr 1) and 0x3f
            if ((type == SEI_PREFIX || type == SEI_SUFFIX) && n >= 3) {
                removed += stripSeiNal(buffer, nal + 2, nal + n)
            }
            pos = nal + n
        }
        return removed
    }

    private class RbspReader(private val buffer: ByteBuffer, start: Int, private val end: Int) {
        var at = start; private set
        var lastPhysical = -1; private set
        private var zeros = 0

        /** Next logical RBSP byte, skipping emulation-prevention 0x03 bytes. */
        fun read(): Int {
            while (at < end) {
                val physical = at++
                val b = buffer.get(physical).toInt() and 0xff
                if (b == 0x03 && zeros >= 2) {
                    zeros = 0   // the EPB physically breaks the zero run
                    continue
                }
                zeros = if (b == 0) zeros + 1 else 0
                lastPhysical = physical
                return b
            }
            lastPhysical = -1
            return -1
        }
    }

    private fun stripSeiNal(buffer: ByteBuffer, start: Int, end: Int): Int {
        val reader = RbspReader(buffer, start, end)
        var removed = 0
        while (reader.at < end) {
            var payloadType = 0
            var typePhysical = -1
            var b: Int
            do {
                b = reader.read()
                if (b < 0) return removed
                payloadType += b
                typePhysical = reader.lastPhysical
            } while (b == 0xff && payloadType < 0xffff)
            var payloadSize = 0
            do {
                b = reader.read()
                if (b < 0) return removed
                payloadSize += b
            } while (b == 0xff && payloadSize < 0xffff)
            if (payloadSize <= 0) continue
            val first = IntArray(8) { -1 }
            var read = 0
            var truncated = false
            for (i in 0 until payloadSize) {
                val v = reader.read()
                if (v < 0) { truncated = true; break }
                if (read < first.size) first[read] = v
                read++
            }
            if (truncated) return removed
            if (payloadType == SEI_T35 && typePhysical >= 0 && isHdr10PlusT35(first, minOf(read, first.size))) {
                buffer.put(typePhysical, SEI_UNSPECIFIED.toByte())
                removed++
            }
        }
        return removed
    }

    private fun isHdr10PlusT35(payload: IntArray, n: Int): Boolean {
        if (n < 4 || payload[0] != 0xB5) return false
        var at = 1
        if (payload[at] == 0xFF) {
            if (n < 6) return false
            at += 2   // country_code_extension_byte, then the provider bytes
        }
        return at + 1 < n && payload[at] == 0x00 && payload[at + 1] == 0x3C
    }
}
