package space.nuvio.playlab.ab301226

import java.io.Closeable
import java.io.IOException
import java.io.InputStream
import java.net.HttpURLConnection
import java.net.InetAddress
import java.net.InetSocketAddress
import java.net.Proxy
import java.net.ProxySelector
import java.net.ServerSocket
import java.net.Socket
import java.net.SocketAddress
import java.net.SocketException
import java.net.URI
import java.net.URL
import java.util.UUID
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.Executors
import java.util.concurrent.Semaphore
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicLong

/** AOSP RouteSelector asks about the origin. The JDK can pass the complete resource.
 * Media requests are independently restricted to the one exact URL in open() and respond(). */
internal object LocalOnly : ProxySelector() {
    private val root = AtomicLong()
    private val file = AtomicLong()
    private val denied = AtomicLong()
    @Volatile var allowed: String? = null
        set(value) {
            if (value != null) {
                root.set(0)
                file.set(0)
                denied.set(0)
            }
            field = value
        }

    fun metrics() = " proxy_root=" + root.get() + " proxy_file=" + file.get() +
        " proxy_denied=" + denied.get()

    private fun refuse(): Nothing {
        denied.incrementAndGet()
        throw SecurityException("Unexpected address")
    }

    override fun select(uri: URI): List<Proxy> {
        val active = allowed ?: refuse()
        val authority = "127.0.0.1:" + uri.port
        val endpoint = "http://" + authority
        if (uri.scheme != "http" || uri.host != "127.0.0.1" || uri.port !in 1..65535 ||
            uri.rawAuthority != authority || uri.rawUserInfo != null || uri.rawQuery != null ||
            uri.rawFragment != null || active != endpoint + "/avc.mkv") refuse()
        when (uri.toASCIIString()) {
            endpoint, endpoint + "/" -> root.incrementAndGet()
            active -> file.incrementAndGet()
            else -> refuse()
        }
        return listOf(Proxy.NO_PROXY)
    }

    override fun connectFailed(uri: URI, sa: SocketAddress, ioe: IOException) = Unit
}

/** Single immutable stream, no files chosen by the client, no redirects or DNS. */
internal class LoopServer(
    private val size: Long,
    private val source: () -> InputStream
) : Closeable {
    private val address = InetAddress.getByAddress(byteArrayOf(127, 0, 0, 1))
    private val session = UUID.randomUUID().toString()
    private val listener = ServerSocket().apply {
        try {
            bind(InetSocketAddress(address, 0), 8)
            check(inetAddress == address)
        } catch (problem: Exception) {
            close()
            throw problem
        }
    }
    val port = listener.localPort
    private val host = "127.0.0.1:" + port
    val uri = "http://" + host + "/avc.mkv"
    val headers get() = mapOf("X-Play-Lab" to session, "Range" to "bytes=0-")
    private val done = AtomicBoolean()
    private val connections = ConcurrentHashMap.newKeySet<Socket>()
    private val permits = Semaphore(8)
    private val pool = Executors.newFixedThreadPool(8) { r -> Thread(r, "lab-reply").apply { isDaemon = true } }
    private val bytes = AtomicLong()
    val read = AtomicLong()
    private val requests = AtomicLong()
    private val rejected = AtomicLong()
    private val errors = AtomicLong()
    private val aborted = AtomicLong()
    private val partial = AtomicLong()
    private val whole = AtomicLong()
    private val range = Regex("""bytes=([0-9]{1,19})-([0-9]{0,19})""")

    fun metrics() = " bytes=" + bytes.get() + " read_bytes=" + read.get() +
        " requests=" + requests.get() + " errors=" + errors.get() +
        " rejected=" + rejected.get() + " aborted=" + aborted.get() +
        " range206=" + partial.get() + " full200=" + whole.get() + LocalOnly.metrics()

    fun connect(url: URL): HttpURLConnection {
        if (done.get() || url.toExternalForm() != uri) throw IOException("Unexpected endpoint")
        return (url.openConnection(Proxy.NO_PROXY) as HttpURLConnection).apply {
            instanceFollowRedirects = false
            setRequestProperty("X-Play-Lab", session)
        }
    }

    init {
        Thread({
            while (!done.get()) {
                val socket = try { listener.accept() } catch (_: IOException) {
                    if (!done.get()) errors.incrementAndGet()
                    break
                }
                if (socket.inetAddress != address || !permits.tryAcquire()) {
                    rejected.incrementAndGet()
                    runCatching { socket.close() }
                    continue
                }
                connections.add(socket)
                try {
                    if (done.get()) throw IllegalStateException()
                    pool.execute {
                        try {
                            socket.use {
                                it.soTimeout = 2500
                                respond(it)
                            }
                        } catch (_: SocketException) {
                            // Media3 can seek away from an active GET to inspect the index.
                            if (!done.get()) aborted.incrementAndGet()
                        } catch (_: Exception) {
                            if (!done.get()) errors.incrementAndGet()
                        } finally {
                            connections.remove(socket)
                            permits.release()
                        }
                    }
                } catch (_: RuntimeException) {
                    if (!done.get()) errors.incrementAndGet()
                    connections.remove(socket)
                    permits.release()
                    runCatching { socket.close() }
                }
            }
        }, "lab-accept").apply { isDaemon = true; start() }
    }

    private fun respond(socket: Socket) {
        requests.incrementAndGet()
        val input = socket.getInputStream().buffered()
        val output = socket.getOutputStream()
        fun status(head: String) = output.write(("HTTP/1.1 " + head + "\r\nConnection: close\r\n\r\n")
            .toByteArray(Charsets.US_ASCII))
        fun reject(code: String = "403 Forbidden") {
            rejected.incrementAndGet()
            val tail = if (code.startsWith("416")) "\r\nContent-Range: bytes */" + size else ""
            status(code + tail + "\r\nContent-Length: 0")
        }
        // Bound the whole header and require CRLF. Never read or execute a request body.
        val raw = StringBuilder()
        while (!raw.endsWith("\r\n\r\n")) {
            val c = input.read()
            if ((c !in 32..126 && c != 13 && c != 10) || raw.length >= 8192) return reject()
            raw.append(c.toChar())
        }
        val lines = raw.toString().dropLast(4).split("\r\n")
        if (lines[0] != "GET /avc.mkv HTTP/1.1") return reject()
        val fields = HashMap<String, String>()
        for (line in lines.drop(1)) {
            val idx = line.indexOf(':')
            if (idx <= 0 || line.any { it == '\r' || it == '\n' }) return reject()
            val key = line.substring(0, idx).lowercase()
            if (key.any { !it.isLetterOrDigit() && it != '-' } ||
                fields.put(key, line.substring(idx + 1).trim()) != null) return reject()
        }
        if (fields["host"] != host || fields["x-play-lab"] != session ||
            "transfer-encoding" in fields || "content-length" in fields) return reject()
        val request = fields["range"]
        val invalid = "416 Range Not Satisfiable"
        var first = 0L
        var last = size - 1
        if (request != null) {
            val parts = range.matchEntire(request)?.groupValues ?: return reject(invalid)
            first = parts[1].toLongOrNull() ?: return reject(invalid)
            if (parts[2].isNotEmpty()) last = minOf(last, parts[2].toLongOrNull() ?: return reject(invalid))
            if (first > last) return reject(invalid)
        }
        var remaining = last - first + 1
        val head = if (request == null) {
            whole.incrementAndGet()
            "200 OK"
        } else {
            partial.incrementAndGet()
            "206 Partial Content\r\nContent-Range: bytes " + first + "-" + last + "/" + size
        }
        source().use { stream ->
            var skip = first
            while (skip > 0) {
                val skipped = stream.skip(skip)
                if (skipped <= 0) throw IOException("Seek failed")
                skip -= skipped
            }
            status(head + "\r\nAccept-Ranges: bytes\r\nContent-Type: video/x-matroska" +
                "\r\nCache-Control: no-store\r\nContent-Length: " + remaining)
            val buf = ByteArray(64 * 1024)
            while (!done.get() && remaining > 0) {
                val n = stream.read(buf, 0, minOf(buf.size.toLong(), remaining).toInt())
                if (n <= 0) throw IOException("Unexpected EOF")
                output.write(buf, 0, n)
                bytes.addAndGet(n.toLong())
                remaining -= n
            }
        }
    }

    override fun close() {
        if (!done.compareAndSet(false, true)) return
        runCatching { listener.close() }
        for (socket in connections) runCatching { socket.close() }
        pool.shutdownNow()
    }
}
