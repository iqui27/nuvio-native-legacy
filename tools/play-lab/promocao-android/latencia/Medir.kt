package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultHttpDataSource
import java.io.Closeable
import java.net.InetAddress
import java.net.ServerSocket
import java.net.Socket
import java.net.SocketException
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.CopyOnWriteArrayList
import java.util.concurrent.CountDownLatch
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicInteger

private const val TOTAL = 5_490_455_272L
private const val INDICE = 2_497
private const val PREFIXO = 512 * 1024
private const val BLOCO = 3_750_000
private const val PACOTE = 16 * 1024
private const val TAXA = 16L * 1024 * 1024
private val dados = ByteArray(PACOTE + 251) { (it % 251).toByte() }

private fun aguardar(ate: Long) {
    while (true) {
        val falta = ate - System.nanoTime()
        if (falta <= 0) return
        Thread.sleep(falta / 1_000_000, (falta % 1_000_000).toInt())
    }
}

private class Pedido(val inicio: Long, val instante: Long) {
    @Volatile var enviados = 0L
    var interrompido = false
}

// Um servidor e uma porta efêmera por ensaio. Os workers podem consumir o
// corpo em paralelo. A taxa se aplica por conexão, inclusive a respostas 200.
private class Servidor(val atraso: Long, adotar: Boolean) : Closeable {
    private val porta = ServerSocket(0, 10, InetAddress.getByName("127.0.0.1"))
    val uri = Uri.parse("http://127.0.0.1:${porta.localPort}/video.mkv")
    val promotora = CountDownLatch(if (adotar) 1 else 0)
    val chegou = CountDownLatch(1)
    val pedidos = CopyOnWriteArrayList<Pedido>()
    val erros = AtomicInteger()
    private val abertos = ConcurrentHashMap.newKeySet<Socket>()
    private val tarefas = Executors.newFixedThreadPool(MediaHttpBudget.LIMIT + 1) { r ->
        Thread(r).apply { isDaemon = true }
    }
    private val receptor = Thread {
        while (!porta.isClosed) {
            try {
                val s = porta.accept()
                abertos.add(s)
                tarefas.submit {
                    try { s.use { enviar(it) } }
                    catch (_: SocketException) { /* cancelou antes dos cabeçalhos */ }
                    catch (_: Exception) { erros.incrementAndGet() }
                    finally { abertos.remove(s) }
                }
            } catch (_: SocketException) {
                if (!porta.isClosed) erros.incrementAndGet()
            }
        }
    }.apply { isDaemon = true; start() }

    private fun enviar(s: Socket) {
        s.soTimeout = 4000
        s.sendBufferSize = PACOTE
        s.tcpNoDelay = true
        val entrada = s.getInputStream().bufferedReader()
        val cab = generateSequence { entrada.readLine() }.takeWhile { it.isNotEmpty() }.toList()
        if (cab.isEmpty()) return
        check(cab.first().startsWith("GET /video.mkv "))
        val faixa = cab.firstOrNull { it.startsWith("Range:", true) }?.substringAfter("bytes=")
        val inicio = faixa?.substringBefore('-')?.toLong() ?: 0
        val fim = minOf(TOTAL - 1, faixa?.substringAfter('-')?.toLongOrNull() ?: TOTAL - 1)
        check(inicio in 0L..fim)
        val pedido = Pedido(inicio, System.nanoTime())
        pedidos.add(pedido)
        chegou.countDown()
        check(promotora.await(5, TimeUnit.SECONDS))
        aguardar(pedido.instante + atraso)
        val status = if (faixa == null) "200 OK" else "206 Partial Content\r\nContent-Range: bytes $inicio-$fim/$TOTAL"
        val comprimento = fim - inicio + 1
        try {
            val saida = s.getOutputStream()
            saida.write(("HTTP/1.1 $status\r\nContent-Length: $comprimento\r\nAccept-Ranges: bytes\r\n" +
                "Content-Type: video/x-matroska\r\nConnection: close\r\n\r\n").toByteArray())
            val t = System.nanoTime()
            while (pedido.enviados < comprimento) {
                val n = minOf(PACOTE.toLong(), comprimento - pedido.enviados).toInt()
                val offset = ((inicio + pedido.enviados) % 251).toInt()
                aguardar(t + pedido.enviados * 1_000_000_000 / TAXA)
                saida.write(dados, offset, n)
                pedido.enviados += n
            }
        } catch (_: SocketException) {
            // A promoção, o salto e o fim da medição podem fechar a conexão.
            // Conta-se apenas o que write() conseguiu concluir.
            pedido.interrompido = true
        }
    }

    override fun close() {
        promotora.countDown()
        porta.close()
        receptor.join(2000)
        // Um worker especulativo pode ter fechado o lado cliente sem que o
        // servidor já saiba. Encerre os sockets depois do close do leitor.
        abertos.forEach { it.close() }
        tarefas.shutdown()
        check(!receptor.isAlive && tarefas.awaitTermination(5, TimeUnit.SECONDS))
    }
}

private fun ensaio(modo: String, atrasoMs: Int, adotar: Boolean): String {
    val servidor = Servidor(atrasoMs * 1_000_000L, adotar)
    val http = DefaultHttpDataSource.Factory().setConnectTimeoutMs(3000).setReadTimeoutMs(5000)
    val preparo = HttpPreparo(http, MediaHttpBudget::tryAcquirePreload) { error("vaga") }
    val rede = ParaleloDataSource.Factory(null, emptyMap(), http)
    val origem = OrigemPlayer(if (adotar) preparo else rede, CargaPlayer(), true)
    val leitor = origem.createDataSource()
    val fila = Executors.newSingleThreadExecutor()
    val indice = TOTAL - INDICE
    fun abrir(pos: Long) {
        val pedido = DataSpec.Builder().setUri(servidor.uri).setPosition(pos).build()
        check(leitor.open(pedido) == TOTAL - pos)
    }
    val alvo = when (modo) {
        "continuo" -> BLOCO
        "salto" -> 8 + INDICE
        "indice" -> INDICE
        else -> error("modo")
    }
    val buffer = ByteArray(alvo)
    var lidos = 0
    var primeira = 0L
    var prefixo = 0L
    var inicio = 0L
    var fim = 0L
    var enviados = 0L
    var erro = ""
    fun lerAte(limite: Int) {
        while (lidos < limite) {
            val n = leitor.read(buffer, lidos, minOf(65_536, limite - lidos))
            check(n > 0)
            if (lidos == 0) primeira = System.nanoTime()
            lidos += n
        }
    }
    try {
        val carga = fila.submit {
            try {
                if (!adotar) inicio = System.nanoTime()
                abrir(if (modo == "indice") indice else 0L)
                if (modo != "indice") lerAte(8)
                if (modo == "salto") {
                    leitor.close()
                    abrir(indice)
                }
                if (modo == "continuo") {
                    lerAte(PREFIXO)
                    prefixo = System.nanoTime()
                }
                lerAte(alvo)
                if (modo != "continuo")
                    check(leitor.read(ByteArray(1), 0, 1) == C.RESULT_END_OF_INPUT)
                fim = System.nanoTime()
                enviados = servidor.pedidos.sumOf { it.enviados }
            } finally { leitor.close() }
        }
        if (adotar) {
            check(servidor.chegou.await(4, TimeUnit.SECONDS))
            aguardar(servidor.pedidos.first().instante + servidor.atraso / 2)
            inicio = System.nanoTime()
            check(preparo.adotar())
            publicar(origem, pronto = false, bufferMs = 0L, episodio = false, pausaPedida = false, limitedSession = false)
            origem.fabrica = rede
            servidor.promotora.countDown()
        }
        carga.get(15, TimeUnit.SECONDS)
        for (i in buffer.indices) {
            val pos = when {
                modo == "indice" -> indice + i
                modo == "salto" && i >= 8 -> indice + i - 8
                else -> i.toLong()
            }
            check(buffer[i] == (pos % 251).toByte())
        }
    } catch (e: Exception) {
        erro = (e.cause ?: e).javaClass.simpleName
    } finally {
        servidor.promotora.countDown()
        fila.shutdownNow()
        check(fila.awaitTermination(5, TimeUnit.SECONDS))
        servidor.close()
    }
    val limite = System.nanoTime() + 3_000_000_000
    while (MediaHttpBudget.active() != 0 || MediaHttpBudget.available() != MediaHttpBudget.LIMIT) {
        check(System.nanoTime() < limite)
        Thread.sleep(1)
    }
    check(MediaHttpBudget.peak() <= MediaHttpBudget.LIMIT)
    if (servidor.erros.get() > 0) erro = "Servidor"
    val pedidos = servidor.pedidos
    val espera = if (adotar && pedidos.isNotEmpty()) inicio - pedidos.first().instante else 0L
    fun desdeClique(t: Long) = if (t > 0) t - inicio else -1L
    return listOf(espera, desdeClique(primeira), desdeClique(prefixo), desdeClique(fim), lidos,
        pedidos.count { it.instante <= fim }, pedidos.count { it.instante <= primeira },
        pedidos.getOrNull(1)?.inicio ?: -1L, pedidos.count { it.interrompido },
        enviados, pedidos.size, pedidos.sumOf { it.enviados }, erro.ifEmpty { "ok" }).joinToString(",")
}

fun main() {
    while (true) {
        val linha = readLine() ?: return
        val (modo, atraso, tipo) = linha.split(' ')
        println(ensaio(modo, atraso.toInt(), tipo == "adocao"))
    }
}
