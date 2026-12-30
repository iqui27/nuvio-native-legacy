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
    val nome = System.getProperty("lab.arquivo").also { check(it in listOf("final", "frente")) }
    private val dados = File("$nome.mkv").readBytes()
    private val layout = DataInputStream(File("$nome.layout").inputStream()).use { f ->
        LongArray(50) { f.readLong() }
    }
    val total = layout[0]
    val cues = layout[1]
    val clusters = layout.copyOfRange(2, 50)
    init {
        check(total == dados.size.toLong())
        check(dados.copyOfRange(cues.toInt(), cues.toInt() + 4)
            .contentEquals(byteArrayOf(0x1c, 0x53, 0xbb.toByte(), 0x6b)))
        for (p in clusters) check(dados.copyOfRange(p.toInt(), p.toInt() + 4)
            .contentEquals(byteArrayOf(0x1f, 0x43, 0xb6.toByte(), 0x75)))
    }
    fun escrever(s: Socket, inicio: Long, n: Int) = s.getOutputStream().write(dados, inicio.toInt(), n)
}

internal class Pedido(val inicio: Long, val fim: Long, val instante: Long, val ativos: Int) {
    val escritas = ArrayList<Pair<Long, Long>>()
    var enviados = 0L
    fun ate(t: Long): Long = escritas.lastOrNull { it.first <= t }?.second ?: 0L
}

// Controle restrito ao loopback e a uma única rota estática sem autenticação.
internal class ServidorSalto(private val atraso: Long, private val perfil: String) : Closeable {
    private val porta = ServerSocket(0, 12, InetAddress.getByName("127.0.0.1")).apply { soTimeout = 20 }
    val uri = Uri.parse("http://127.0.0.1:${porta.localPort}/video.mkv")
    val pedidos = CopyOnWriteArrayList<Pedido>()
    val erros = AtomicInteger()
    private val ultimaFilaVazia = AtomicLong()
    private val abertos = ConcurrentHashMap.newKeySet<Socket>()
    private val cabecalhos = ConcurrentHashMap.newKeySet<Socket>()
    private val tarefas = Executors.newFixedThreadPool(MediaHttpBudget.LIMIT + 2) { r ->
        Thread(r).apply { isDaemon = true }
    }
    private val receptor = Thread {
        while (!porta.isClosed) {
            try {
                val s = porta.accept()
                abertos.add(s)
                cabecalhos.add(s)
                tarefas.submit {
                    try { s.use { responder(it) } }
                    catch (_: SocketException) { /* cancelamento ou troca de faixa */ }
                    catch (_: Exception) { erros.incrementAndGet() }
                    finally { cabecalhos.remove(s); abertos.remove(s) }
                }
            } catch (_: SocketTimeoutException) {
                if (cabecalhos.isEmpty()) ultimaFilaVazia.set(System.nanoTime())
            } catch (_: SocketException) {
                if (!porta.isClosed) erros.incrementAndGet()
            }
        }
    }.apply { isDaemon = true; start() }

    // Após fechar o leitor, uma conexão aceita pelo kernel ainda pode estar
    // na fila da origem local. Não atribuir esses pedidos à busca seguinte.
    // A barreira está fora das janelas cronometradas.
    fun drenar() {
        val agora = System.nanoTime()
        while (ultimaFilaVazia.get() <= agora) {
            check(System.nanoTime() - agora < 5_000_000_000L)
            Thread.sleep(1)
        }
        // Encerrar um GET antes de enviar os cabeçalhos pode disparar uma
        // nova tentativa de HttpURLConnection depois do fim lógico da fonte.
        // Só cortar escritas especulativas após a primeira resposta.
        abertos.forEach { it.close() }
    }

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
        val fim = minOf(Midia.total - 1, faixa.substringAfter('-').toLongOrNull() ?: Midia.total - 1)
        check(inicio in 0L..fim)
        val p = Pedido(inicio, fim, System.nanoTime(), MediaHttpBudget.active())
        pedidos.add(p)
        aguardar(p.instante + atraso)
        val total = if (perfil == "invalido" && inicio == Midia.cues) Midia.total - 1 else Midia.total
        val n = fim - inicio + 1
        val saida = s.getOutputStream()
        saida.write(("HTTP/1.1 206 Partial Content\r\nContent-Range: bytes $inicio-$fim/$total\r\n" +
            "Content-Length: $n\r\nContent-Type: video/x-matroska\r\nAccept-Ranges: bytes\r\n" +
            "Connection: close\r\n\r\n").toByteArray())
        val corte = if (inicio != 0L) n else when (perfil) {
            "pausa4", "truncado" -> 4096L
            "pausa96" -> 98304L
            else -> n
        }
        val origem = System.nanoTime()
        while (p.enviados < n && !s.isClosed) {
            val depois = p.enviados >= corte
            if (depois && perfil == "truncado") break
            val pausa = if (depois) 700_000_000L else 0L
            aguardar(origem + pausa + p.enviados * 1_000_000_000 / (16L * 1024 * 1024))
            val pacote = minOf(16384L, (if (depois) n else corte) - p.enviados).toInt()
            Midia.escrever(s, inicio + p.enviados, pacote)
            if (p.enviados == 0L) cabecalhos.remove(s)
            p.enviados += pacote
            p.escritas.add(System.nanoTime() to p.enviados)
        }
    }

    override fun close() {
        porta.close()
        receptor.join(2000)
        abertos.forEach { it.close() }
        tarefas.shutdown()
        check(!receptor.isAlive && tarefas.awaitTermination(5, TimeUnit.SECONDS))
        check(erros.get() == 0 && abertos.isEmpty())
    }
}
