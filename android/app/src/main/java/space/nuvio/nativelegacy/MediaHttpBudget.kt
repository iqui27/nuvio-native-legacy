package space.nuvio.nativelegacy

import java.io.IOException
import java.io.InterruptedIOException
import java.net.HttpURLConnection
import java.net.URL
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.Semaphore
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicInteger
import java.util.concurrent.atomic.AtomicLong
import android.util.Log

/** Owns progressive-player and thumbnail HTTP exchanges from opening through disconnect.
 * This counts owned exchanges, not hidden idle sockets in Android's HTTP implementation. */
internal object MediaHttpBudget {
    const val LIMIT = 4
    private val permits = Semaphore(LIMIT, true)
    // OBJECT-STORAGE HOSTS (06/11/2026, Cloudflare R2 behind PenguPlay): the 4-connection cap exists for debrid
    // CDNs that limit connections per user (TorBox, 22-23/10). R2 has no such limit, but answers each request only
    // after ~865 ms and serves one range per request; with the player holding all 4 slots for most of the run the
    // thumbnail lanes got 1-2, and Dune 4K took 12.2 min. Only an explicit capacity grant gives a host its own
    // EXTRA slots; refusing multi-range alone says nothing about its connection limit.
    const val EXTRA = 6
    private val extra = Semaphore(EXTRA, true)
    private val extraHosts: MutableSet<String> = ConcurrentHashMap.newKeySet()
    // NEVER FOR DEBRID CDNs (17/11/2026, Quest 3, Dune 4K): TorBox's servers also refuse multi-range, so they got
    // these lanes too; player + thumbnails reached 10-14 connections to one server, and each time (nexus-254 15:29,
    // nexus-040 16:09, nexus-378 16:11) that server stopped answering this IP within a minute and stayed shut for
    // 45+ min (the PC on the same network timed out too, while servers we used with <= 5 still answered).
    private val PER_USER_LIMIT = Regex("""(^|\.)(tb-cdn\.st|torbox\.app|real-debrid\.com|rdeb\.io|alldebrid\.com|debrid\.it|premiumize\.me|debrid-link\.(com|fr)|offcloud\.com|easydebrid\.com)$""")
    internal fun limitsPerUser(host: String) = PER_USER_LIMIT.containsMatchIn(host.trimEnd('.').lowercase())
    // ONE SLOT FOR C (27/11/2026, Shield, TorBox nexus-272): the C readers (thumbnails, mkvass, DTS) open their own
    // sockets outside this budget; with the player's 4 the TV had 7 open to one TorBox server and it stopped
    // answering. On these hosts the player keeps 3 and rede.c lets C hold at most 1 (debridEntrar): 4 in all.
    const val DEBRID_PLAYER = 3
    private val debridPlayer = Semaphore(DEBRID_PLAYER, true)
    // A seek or the very first range can start even if thumbnails are already busy.
    // Reserve before joining either queue so a waiting thumbnail cannot hold a player slot.
    private val sharedThumbnails = Semaphore(LIMIT - 1, true)
    private val debridThumbnails = Semaphore(DEBRID_PLAYER - 1, true)

    // SHARED REFUSAL PAUSE (27/11/2026): rede.c's #385 table, now fed and read from here too. A debrid node that
    // refused a connection is left alone by the hardware thumbnails and the C side readers together, instead of each
    // reconnecting on its own (12:39: six refused connects in 2 s). As on the .tpk the player never waits on it; a
    // refusal the player gets opens it, so the side readers leave that node to the player.
    @JvmStatic private external fun calmaFaltaNativa(url: String): Long
    @JvmStatic private external fun calmaRecusouNativa(url: String, erro: Int): Long
    @JvmStatic private external fun calmaAtendeuNativa(url: String)
    @Volatile private var nativo = true
    private val emPausa: MutableSet<String> = ConcurrentHashMap.newKeySet()
    /** ms left in the pause of url's host after a refused connection (0 = free; never for other hosts). */
    fun pausaMs(url: URL): Long {
        if (!nativo || !limitsPerUser(url.host)) return 0
        return try { calmaFaltaNativa(url.toString()) } catch (e: UnsatisfiedLinkError) { nativo = false; 0 }
    }
    /** A connection to url failed: refusals (name, refused/no route, TLS handshake) open or double the pause. */
    fun recusou(url: URL, e: Throwable) {
        if (!nativo || !limitsPerUser(url.host)) return
        val codigo = when (e) {
            is java.net.UnknownHostException -> 6
            is java.net.ConnectException, is java.net.NoRouteToHostException -> 7
            is javax.net.ssl.SSLHandshakeException -> 35
            else -> return
        }
        try { calmaRecusouNativa(url.toString(), codigo); emPausa.add(url.host.lowercase()) }
        catch (e2: UnsatisfiedLinkError) { nativo = false }
    }
    /** url's host answered: its pause (and the doubling) ends. Native call only while a pause was opened here. */
    fun atendeu(url: URL) {
        if (!nativo || !emPausa.remove(url.host.lowercase())) return
        try { calmaAtendeuNativa(url.toString()) } catch (e: UnsatisfiedLinkError) { nativo = false }
    }
    // REQUEST RATE ON DEBRID SERVERS (17/11/2026, Quest 3, TorBox): every TorBox server that saw >= ~250 requests in
    // a minute from this IP (250-334) stopped answering it for ~1 h; the ones below (241, 142) never did. Thumbnail
    // requests to a debrid host take a slot at least THUMB_GAP_MS apart, per host, before the permit: at most
    // 120/min from thumbnails. A burst guard only: with multi-range working (~10 keyframes per request) thumbnails
    // need under 1 request/s and are not slowed.
    const val THUMB_GAP_MS = 500L
    private val proximoSlot = ConcurrentHashMap<String, Long>()
    internal fun ritmoDebrid(host: String, owner: String, checkCancelled: () -> Unit) {
        if (!owner.startsWith("thumbnail") || !limitsPerUser(host)) return
        val h = host.lowercase()
        val agora = System.nanoTime() / 1_000_000
        var meu = 0L
        proximoSlot.compute(h) { _, v -> meu = maxOf(agora, v ?: 0L); meu + THUMB_GAP_MS }
        while (true) {
            checkCancelled()
            val falta = meu - System.nanoTime() / 1_000_000
            if (falta <= 0) return
            Thread.sleep(minOf(falta, 100L))
        }
    }
    fun allowThumbnailLanes(host: String) {
        if (limitsPerUser(host)) return
        if (extraHosts.add(host.lowercase())) Log.i("nuvio-http-budget", "[http-budget] own thumbnail slots for ${host.lowercase()}: +$EXTRA")
    }
    internal fun hasOwnLanes(host: String?) = host != null && host.lowercase() in extraHosts
    // BORROWED PLAYER SLOTS (06/11/2026, to bring R2 Dune from ~4 to ~3 min): with a 4K file's buffer at its byte
    // cap the player stops loading and its 4 shared slots sit idle. An own-lane thumbnail request may borrow one when
    // nobody is queued for them, at least one would stay free, and fewer than BORROW_MAX are out: at most
    // EXTRA + BORROW_MAX = 9 thumbnail connections and never more than 10 in all (R2 refused at 12, 10 never did).
    // A borrowed slot comes back after one ~1 s request; the player's ~11 s buffer covers the wait.
    const val BORROW_MAX = 3
    private val borrowed = AtomicInteger()
    private fun tryBorrow(): Boolean {
        if (permits.hasQueuedThreads() || permits.availablePermits() < 2 || !sharedThumbnails.tryAcquire()) return false
        if (borrowed.incrementAndGet() <= BORROW_MAX && permits.tryAcquire()) return true
        borrowed.decrementAndGet()
        sharedThumbnails.release()
        return false
    }
    private fun release(sem: Semaphore, isBorrowed: Boolean, debrid: Boolean, thumbnail: Boolean) {
        sem.release()
        if (debrid) debridPlayer.release()
        if (isBorrowed) borrowed.decrementAndGet()
        if (thumbnail && sem === permits) sharedThumbnails.release()
        if (thumbnail && debrid) debridThumbnails.release()
    }
    private data class Lease(val host: String, val owner: String, val onRelease: ()->Unit, val sem: Semaphore,
                             val isBorrowed: Boolean = false, val debrid: Boolean = false)
    private val leases = ConcurrentHashMap<HttpURLConnection, Lease>()
    private val current = AtomicInteger()
    private val peak = AtomicInteger()
    private val opens = AtomicLong()
    private val waitMs = AtomicLong()
    private val byHost = ConcurrentHashMap<String, AtomicInteger>()
    private val threadWait = object : ThreadLocal<Long>() { override fun initialValue() = 0L }
    fun threadWaitNanos(): Long = threadWait.get() ?: 0L

    // The serial preloader follows redirects inside Media3, so its final host is
    // unknown here. Charge even a non-debrid entry URL against both budgets.
    // Detail and Next share a single speculative exchange. Never queue for it.
    // DASH and HLS with separate audio open two loaders for the same preload.
    // Each one is charged; the exchange itself stays single until all close.
    private val preloading = AtomicInteger()
    private val preloadGates = arrayOf(debridThumbnails, sharedThumbnails, debridPlayer, permits)
    private fun releasePreload(held: Int) {
        for (i in held - 1 downTo 0) preloadGates[i].release()
        preloading.decrementAndGet()
    }
    private fun joinPreload(additional: Boolean): Boolean {
        if (!additional) return preloading.compareAndSet(0, 1)
        while (true) {
            val n = preloading.get()
            if (n == 0) return false
            if (preloading.compareAndSet(n, n + 1)) return true
        }
    }
    /** [additional]: another loader of the preload that already holds the exchange. */
    fun tryAcquirePreload(additional: Boolean = false): AutoCloseable? {
        if (permits.availablePermits() < 2 || debridPlayer.availablePermits() < 2 ||
            !joinPreload(additional)) return null
        var held = 0
        for (gate in preloadGates) {
            if (gate.hasQueuedThreads() || !gate.tryAcquire()) {
                releasePreload(held)
                return null
            }
            held++
        }
        // A concurrent player may have claimed the spare during the checks.
        if (permits.availablePermits() == 0 || debridPlayer.availablePermits() == 0) {
            releasePreload(held)
            return null
        }
        peak.accumulateAndGet(current.incrementAndGet(), ::maxOf)
        opens.incrementAndGet()
        val released = AtomicBoolean()
        return AutoCloseable {
            if (released.compareAndSet(false, true)) {
                current.decrementAndGet()
                releasePreload(held)
            }
        }
    }

    fun open(url: URL, owner: String, factory: (URL) -> HttpURLConnection = { it.openConnection() as HttpURLConnection },
             checkCancelled: () -> Unit = {}): HttpURLConnection = openOwned(url,owner,factory,checkCancelled,{})
    fun openOwned(url: URL, owner: String, factory: (URL) -> HttpURLConnection,
             checkCancelled: () -> Unit, onRelease: ()->Unit): HttpURLConnection {
        val start = System.nanoTime()
        val thumbnail = owner.startsWith("thumbnail")
        val timelinePermit = if (thumbnail) ThumbnailPipelineTimeline.enter(ThumbnailTimeline.State.PERMIT) else null
        val own = thumbnail && hasOwnLanes(url.host)
        var sem = if (own) extra else permits
        var isBorrowed = false
        // Player and hardware-thumbnail reads share the 3 debrid slots; C keeps its 1 (rede.c).
        val debrid = limitsPerUser(url.host)
        var debridHeld = false
        var debridThumbHeld = false
        var sharedThumbHeld = false
        var mainHeld = false
        fun acquire(gate: Semaphore) {
            while (true) {
                checkCancelled()
                if (gate.tryAcquire(100, TimeUnit.MILLISECONDS)) return
                if (System.nanoTime() - start > TimeUnit.SECONDS.toNanos(45))
                    throw IOException("media HTTP budget wait exceeded 45 seconds")
            }
        }
        try {
            if (thumbnail) {
                val pausa = pausaMs(url)
                if (pausa > 0) throw IOException("thumbnail source host paused after a refused connection (${pausa} ms left)")
                ritmoDebrid(url.host, owner, checkCancelled)
                if (debrid) { acquire(debridThumbnails); debridThumbHeld = true }
                if (!own) { acquire(sharedThumbnails); sharedThumbHeld = true }
            }
            if (debrid) { acquire(debridPlayer); debridHeld = true }
            while (true) {
                checkCancelled()
                if (own) {
                    if (extra.tryAcquire()) { sem = extra; break }
                    if (tryBorrow()) { sem = permits; isBorrowed = true; break }
                }
                if (sem.tryAcquire(100, TimeUnit.MILLISECONDS)) break
                if (System.nanoTime() - start > TimeUnit.SECONDS.toNanos(45))
                    throw IOException("media HTTP budget wait exceeded 45 seconds")
            }
            mainHeld = true
        } catch (e: InterruptedException) {
            Thread.currentThread().interrupt()
            throw InterruptedIOException("media HTTP budget wait cancelled")
        }
        finally {
            timelinePermit?.close()
            if (!mainHeld) {
                if (debridHeld) debridPlayer.release()
                if (sharedThumbHeld) sharedThumbnails.release()
                if (debridThumbHeld) debridThumbnails.release()
            }
        }
        val waited = System.nanoTime() - start
        waitMs.addAndGet(waited / 1_000_000)
        threadWait.set(threadWaitNanos() + waited)
        var connection: HttpURLConnection? = null
        try {
            checkCancelled()
            connection = factory(url)
            checkCancelled()
            val host = url.host.lowercase()
            check(leases.putIfAbsent(connection, Lease(host, owner, onRelease, sem, isBorrowed, debridHeld)) == null) { "HTTP connection already owns a lease" }
            val n = current.incrementAndGet()
            peak.accumulateAndGet(n, ::maxOf)
            opens.incrementAndGet()
            byHost.compute(host) { _, value -> (value ?: AtomicInteger()).also { it.incrementAndGet() } }
            Log.i("nuvio-http-budget", "[http-budget] owner=$owner host=$host active=$n cap=${if (own) "$LIMIT+$EXTRA" else if (debridHeld) "$DEBRID_PLAYER+C1" else "$LIMIT"}${if (isBorrowed) " borrowed=${borrowed.get()}" else ""} waitMs=${waited / 1_000_000}")
            return connection
        } catch (e: Throwable) {
            try { connection?.disconnect() } finally {
                release(sem, isBorrowed, debridHeld, thumbnail)
                onRelease()
            }
            throw e
        }
    }

    fun close(connection: HttpURLConnection?) {
        if (connection == null) return
        ThumbnailPipelineTimeline.bodyEnd(connection)
        val lease = leases.remove(connection)
        try { connection.disconnect() } finally {
            if (lease != null) {
                byHost.computeIfPresent(lease.host) { _, value -> if (value.decrementAndGet() == 0) null else value }
                current.decrementAndGet()
                release(lease.sem, lease.isBorrowed, lease.debrid, lease.owner.startsWith("thumbnail"))
                lease.onRelease()
            }
        }
    }
    fun cancelOwner(owner: String) {
        leases.entries.filter { it.value.owner == owner }.forEach { close(it.key) }
    }
    fun snapshot(): String = "http-exchanges active=${current.get()} appPeak=${peak.get()} cap=$LIMIT opens=${opens.get()} permitWaitMs=${waitMs.get()}"
    fun active() = current.get()
    fun peak() = peak.get()
    fun available() = permits.availablePermits()
}
