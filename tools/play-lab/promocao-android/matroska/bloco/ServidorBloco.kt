package space.nuvio.nativelegacy

import android.net.Uri
import java.io.Closeable
import java.io.DataInputStream
import java.io.File
import java.net.InetAddress
import java.net.ServerSocket
import java.net.Socket
import java.net.SocketException
import java.net.SocketTimeoutException
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.CopyOnWriteArrayList
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicInteger
import java.util.concurrent.atomic.AtomicLong

internal object Midia {
    private val dados = File("final.mkv").readBytes()
    private val layout = DataInputStream(File("final.layout").inputStream()).use { f ->
        LongArray(50) { f.readLong() }
    }
    val total = layout[0]
    val cues = layout[1]
    init {
        check(total == dados.size.toLong())
        check(dados.copyOfRange(cues.toInt(), cues.toInt() + 4)
            .contentEquals(byteArrayOf(0x1c, 0x53, 0xbb.toByte(), 0x6b)))
    }
    fun escrever(s: Socket, inicio: Long, n: Int) = s.getOutputStream().write(dados, inicio.toInt(), n)
}

internal class Pedido(val inicio: Long, val fim: Long, val servidoAte: Long,
                      val instante: Long, val ativos: Int) {
    val escritas = ArrayList<Pair<Long, Long>>()
    var inicioCorpo = 0L
    var enviados = 0L
    fun ate(t: Long): Long = escritas.lastOrNull { it.first <= t }?.second ?: 0L
}

/**
 * Um só relógio para TODAS as respostas. Cada trabalhador reserva no máximo
 * um pacote por vez. Não acumula crédito em períodos sem transmissão.
 */
internal class Link(val bytesPorSegundo: Long) {
    var inicio = 0L
        private set
    var fim = 0L
        private set
    var reservados = 0L
        private set

    @Synchronized fun reservar(p: Pedido, n: Int): Long {
        val agora = System.nanoTime()
        val de = maxOf(fim, agora)
        if (inicio == 0L) inicio = de
        if (p.inicioCorpo == 0L) p.inicioCorpo = de
        val custo = (n * 1_000_000_000L + bytesPorSegundo - 1) / bytesPorSegundo
        fim = de + custo
        reservados += n.toLong()
        return fim
    }
}

internal class ServidorBloco(mib: Int, atrasoMs: Int, private val perfil: String) : Closeable {
    private val atraso = atrasoMs * 1_000_000L
    val link = Link(mib.toLong() * 1024 * 1024)
    private val porta = ServerSocket(0, 12, InetAddress.getByName("127.0.0.1")).apply { soTimeout = 20 }
    val uri = Uri.parse("http://127.0.0.1:${porta.localPort}/video.mkv")
    val pedidos = CopyOnWriteArrayList<Pedido>()
    private val falhas = AtomicInteger()
    private val filaVazia = AtomicLong()
    private val abertos = ConcurrentHashMap.newKeySet<Socket>()
    private val pendentes = ConcurrentHashMap.newKeySet<Socket>()
    private val tarefas = Executors.newFixedThreadPool(MediaHttpBudget.LIMIT + 2) { r ->
        Thread(r).apply { isDaemon = true }
    }
    private val receptor = Thread {
        while (!porta.isClosed) {
            try {
                val s = porta.accept()
                abertos.add(s)
                pendentes.add(s)
                tarefas.submit {
                    try { s.use { responder(it) } }
                    catch (_: SocketException) { /* cancelamento ou troca de faixa */ }
                    catch (_: Exception) { falhas.incrementAndGet() }
                    finally { pendentes.remove(s); abertos.remove(s) }
                }
            } catch (_: SocketTimeoutException) {
                if (pendentes.isEmpty()) filaVazia.set(System.nanoTime())
            } catch (_: SocketException) {
                if (!porta.isClosed) falhas.incrementAndGet()
            }
        }
    }.apply { isDaemon = true; start() }

    private fun aguardar(ate: Long) {
        while (true) {
            val falta = ate - System.nanoTime()
            if (falta <= 0) return
            Thread.sleep(falta / 1_000_000, (falta % 1_000_000).toInt())
        }
    }

    private fun responder(s: Socket) {
        s.soTimeout = 4000
        s.sendBufferSize = 16384
        s.tcpNoDelay = true
        val entrada = s.getInputStream().bufferedReader()
        val cab = generateSequence { entrada.readLine() }.takeWhile { it.isNotEmpty() }.toList()
        if (cab.isEmpty()) return
        check(cab.first().startsWith("GET /video.mkv "))
        val faixa = cab.single { it.startsWith("Range:", true) }.substringAfter("bytes=")
        val inicio = faixa.substringBefore('-').toLong()
        val fim = faixa.substringAfter('-').toLongOrNull() ?: Midia.total - 1
        check(inicio in 0L..fim && fim < Midia.total)
        val servir = when {
            perfil == "sonda_curta" && fim - inicio + 1 == 1_048_576L -> inicio + 262_144L - 1
            perfil == "bloco_curto" && inicio == Observador.fimSonda -> fim - 1
            else -> fim
        }
        val p = Pedido(inicio, fim, servir, System.nanoTime(), MediaHttpBudget.active())
        pedidos.add(p)
        aguardar(p.instante + atraso)
        val n = servir - inicio + 1
        s.getOutputStream().write(("HTTP/1.1 206 Partial Content\r\n" +
            "Content-Range: bytes $inicio-$servir/${Midia.total}\r\nContent-Length: $n\r\n" +
            "Content-Type: video/x-matroska\r\nAccept-Ranges: bytes\r\nConnection: close\r\n\r\n").toByteArray())
        while (p.enviados < n && !s.isClosed) {
            val tamanho = minOf(16_384L, n - p.enviados).toInt()
            val ate = link.reservar(p, tamanho)
            aguardar(ate)
            Midia.escrever(s, inicio + p.enviados, tamanho)
            val enviado = System.nanoTime()
            check(enviado >= ate)
            if (p.enviados == 0L) pendentes.remove(s)
            p.enviados += tamanho
            p.escritas.add(enviado to p.enviados)
        }
    }

    override fun close() {
        // O fim da medição não antecipa o encerramento da resposta pelo servidor.
        // Deixar os cabeçalhos e a primeira escrita saírem para registrar os GETs
        // atrasados sem provocar retry espúrio no HttpURLConnection da JVM.
        val agora = System.nanoTime()
        try {
            while (filaVazia.get() <= agora) {
                check(System.nanoTime() - agora < 5_000_000_000L)
                Thread.sleep(1)
            }
        } finally {
            porta.close()
            receptor.join(2000)
            abertos.forEach { it.close() }
            tarefas.shutdown()
            check(!receptor.isAlive && tarefas.awaitTermination(5, TimeUnit.SECONDS))
        }
        check(falhas.get() == 0 && abertos.isEmpty() && pendentes.isEmpty())
        check(link.reservados >= pedidos.sumOf { it.enviados })
        check(link.reservados * 1_000_000_000L <= (link.fim - link.inicio) * link.bytesPorSegundo)
    }
}
