package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.datasource.DataSpec
import java.io.Closeable
import java.io.IOException
import java.io.InterruptedIOException
import java.net.InetAddress
import java.net.ServerSocket
import java.net.Socket
import java.net.SocketException
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.CountDownLatch
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicInteger
import java.util.concurrent.atomic.AtomicReference

private const val M = 1 shl 20
private const val P = 1 shl 16
private val mudaPedido = setOf("url", "pedido", "sonda_trocada")
private val bloqueio = setOf("interromper_antes", "interromper_depois", "fechar_depois")
private val regulares = setOf("inteiro", "sem_etag", "fraca", "curta", "retry_antes")

internal object PontosDeTeste {
    var alvo = -1L
    var sinal: CountDownLatch? = null
    val executores = java.util.concurrent.CopyOnWriteArrayList<java.util.concurrent.ExecutorService>()
    var registrar = false
    fun esperando(pos: Long) { if (pos == alvo) sinal?.countDown() }
}

/** Falhas sincronizadas por bytes, sem relógio de rede e sem acesso fora do loopback. */
private class Instavel(val caso: String) : Closeable {
    private val loopback = InetAddress.getByName("127.0.0.1")
    private val porta = ServerSocket(0, 12, loopback)
    private val armadilha = ServerSocket(0, 2, loopback)
    private val sockets = ConcurrentHashMap.newKeySet<Socket>()
    private val falha = AtomicReference<Throwable?>()
    private val pool = Executors.newFixedThreadPool(6) { r -> Thread(r).apply { isDaemon = true } }
    val pedidos = AtomicInteger()
    val alvo = AtomicInteger()
    val outra = AtomicInteger()
    val corpoPendente = CountDownLatch(1)
    val continuar = CountDownLatch(1)
    val sonda = if (caso == "curta") M/4 else M
    val uri = Uri.parse("http://127.0.0.1:${porta.localPort}/video.mkv")
    val nova = Uri.parse("http://127.0.0.1:${armadilha.localPort}/video.mkv")
    private val threads = listOf(porta, armadilha).map { server ->
        Thread {
            while (!server.isClosed) {
                try {
                    val s = server.accept()
                    sockets.add(s)
                    pool.submit {
                        try {
                            s.use {
                                if (server === porta) responder(s) else {
                                    outra.incrementAndGet()
                                    s.getOutputStream().write("HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\n\r\n".toByteArray())
                                }
                            }
                        } catch (_: SocketException) {
                            // O leitor cancelou ou recusou esta resposta.
                        } catch (t: Throwable) {
                            falha.compareAndSet(null, t)
                        } finally { sockets.remove(s) }
                    }
                } catch (e: SocketException) {
                    if (!server.isClosed) falha.compareAndSet(null, e)
                }
            }
        }.apply { isDaemon = true; start() }
    }

    private fun responder(s: Socket) {
        s.soTimeout = 3000
        s.tcpNoDelay = true
        val entrada = s.getInputStream().bufferedReader()
        val cab = generateSequence { entrada.readLine() }.takeWhile { it.isNotEmpty() }.toList()
        if (cab.isEmpty()) return
        check(cab.first().startsWith("GET /video.mkv "))
        val r = cab.single { it.startsWith("Range:", true) }.substringAfter("bytes=")
        val inicio = r.substringBefore('-').toLong()
        val fim = r.substringAfter('-').toLong()
        check(inicio in 0L..fim && fim < Midia.total)
        pedidos.incrementAndGet()
        val inicial = inicio == 0L
        val primeiro = inicio == sonda.toLong()
        val vez = if (primeiro) alvo.incrementAndGet() else 0
        val teste = when {
            primeiro -> caso
            inicio == sonda + 4L * M && caso == "mudou_seguinte" -> {
                // A nova versão aparece só depois de o extrator ter recebido
                // o prefixo de 64 KiB do bloco anterior.
                check(continuar.await(6, TimeUnit.SECONDS))
                "mudou"
            }
            inicio == Midia.cues && caso == "sonda_trocada" -> "mudou"
            else -> ""
        }
        val saida = s.getOutputStream()
        if (teste == "redirecionou") {
            saida.write(("HTTP/1.1 302 Found\r\nLocation: $nova\r\nContent-Length: 0\r\n" +
                    "Connection: close\r\n\r\n").toByteArray())
            return
        }
        val de = if (teste == "offset") inicio + 1 else inicio
        val ate = when {
            inicial && caso == "curta" -> sonda - 1L
            teste == "fim" -> fim - 1
            teste == "excesso" -> fim + 1
            else -> fim
        }
        val total = if (teste == "total") Midia.total - 1 else Midia.total
        val tamanho = ate - de + 1
        val cl = if (teste == "comprimento") tamanho - 1 else tamanho
        val mudou = teste == "mudou" || (teste in setOf("retry_mudou", "truncada") && vez > 1)
        val etag = when {
            inicial && caso == "sem_etag" || teste == "perdeu" -> ""
            inicial && caso == "fraca" || teste == "fraca_depois" -> "ETag: W/\"v1\"\r\n"
            mudou -> "ETag: \"v2\"\r\n"
            teste == "duplicou" -> "ETag: \"v1\"\r\nETag: \"v2\"\r\n"
            else -> "ETag: \"v1\"\r\n"
        }
        val status = when (teste) {
            "inteira200" -> "200 OK"
            "invalida416" -> "416 Range Not Satisfiable"
            else -> "206 Partial Content"
        }
        val range = if (status.startsWith("206")) "Content-Range: bytes $de-$ate/$total\r\n" else ""
        val extra = when (teste) {
            "codificada" -> "Content-Encoding: gzip\r\n"
            "com_icy" -> "IcY-MetaInt: 8192\r\n"
            "duplicou_faixa" -> range
            else -> ""
        }
        val tipo = if (teste == "multipart") "multipart/byteranges" else "video/x-matroska"
        saida.write(("HTTP/1.1 $status\r\n$range$etag$extra" +
            "Content-Length: $cl\r\nContent-Type: $tipo\r\nConnection: close\r\n\r\n").toByteArray())
        if (vez == 1 && teste in setOf("retry_antes", "retry_mudou")) return
        if (mudou || teste == "inteira200") {
            saida.write(ByteArray(minOf(cl, P.toLong()).toInt()) { 0x55 })
            return
        }
        var enviados = 0L
        if (primeiro && teste in setOf("inteiro", "curta", "retry_antes", "truncada", "mudou_seguinte",
                                      "interromper_antes", "interromper_depois", "fechar_depois")) {
            if (teste != "interromper_antes") {
                Midia.escrever(s, inicio, P)
                enviados = P.toLong()
            }
            corpoPendente.countDown()
            check(continuar.await(6, TimeUnit.SECONDS))
            if (teste == "truncada") return
        }
        while (enviados < cl) {
            val qtd = minOf(65_536L, cl - enviados).toInt()
            Midia.escrever(s, de + enviados, qtd)
            enviados += qtd
        }
    }

    override fun close() {
        continuar.countDown()
        porta.close()
        armadilha.close()
        for (t in threads) { t.join(2000); check(!t.isAlive) }
        sockets.forEach { it.close() }
        pool.shutdown()
        check(pool.awaitTermination(5, TimeUnit.SECONDS) && sockets.isEmpty())
        falha.get()?.let { throw it }
    }
}

private fun exercitar(caso: String): String {
    Observador.reiniciar("C")
    PontosDeTeste.executores.clear()
    PontosDeTeste.registrar = true
    val servidor = Instavel(caso)
    val fonte = ParaleloDataSource(null, emptyMap(), destinos = DestinosAddon())
    val eventos = Eventos()
    fonte.addTransferListener(eventos)
    val pedido = DataSpec.Builder().setUri(servidor.uri).setFlags(6)
        .setHttpRequestHeaders(mapOf("Icy-MetaData" to "1")).build()
    val problema = AtomicReference<Throwable?>()
    val capturado = CountDownLatch(1)
    val termino = CountDownLatch(1)
    val sonda = servidor.sonda
    val limite = when (caso) {
        "inteiro" -> Midia.total.toInt()
        "mudou_seguinte" -> sonda + 4 * M + P + 12_345
        in mudaPedido -> 4
        else -> sonda + P + 12_345
    }
    var lidos = 0
    var encerrou = 0L
    var esperaFechamento = 0L
    PontosDeTeste.alvo = if (caso == "interromper_antes") sonda.toLong() else (sonda + P).toLong()
    PontosDeTeste.sinal = capturado
    val consumo = Thread {
        try {
            check(fonte.open(pedido) == Midia.total)
            val b = ByteArray(P + 32)
            check(fonte.read(b, 5, 0) == 0)
            while (lidos < limite) {
                val maximo = minOf(limite - lidos, if (lidos % 3 == 1) 713 else P)
                b.fill(0x33)
                val n = fonte.read(b, 7, maximo)
                check(n in 1..maximo && b[6] == 0x33.toByte() && b[7+n] == 0x33.toByte())
                Midia.conferir(lidos, b.copyOfRange(7, 7+n))
                lidos += n
                if (lidos == sonda + P && caso !in bloqueio) servidor.continuar.countDown()
                check(fonte.read(b, 7, 0) == 0)
            }
            if (caso in mudaPedido) {
                fonte.close()
                conferirOrcamento()
                val s = pedido.buildUpon().setPosition(Midia.cues)
                if (caso == "url") s.setUri(servidor.nova)
                if (caso == "pedido") s.setLength(Midia.total - Midia.cues)
                fonte.open(s.build())
                error("a sessão aceitou outra versão ou solicitação")
            }
            if (caso == "inteiro") {
                repeat(2) { check(fonte.read(b, 5, 1) == C.RESULT_END_OF_INPUT) }
                fonte.close()
                conferirOrcamento()
                val antes = servidor.pedidos.get()
                check(fonte.open(pedido.buildUpon().setPosition(Midia.total).build()) == 0L)
                check(fonte.read(b, 0, 0) == 0)
                check(fonte.read(b, 0, 1) == C.RESULT_END_OF_INPUT)
                check(servidor.pedidos.get() == antes)
            }
        } catch (e: Throwable) {
            problema.set(e)
        } finally {
            encerrou = System.nanoTime()
            termino.countDown()
        }
    }.apply { isDaemon = true }
    var tempoCancelamento = 0L
    var inicioCancelamento = 0L
    servidor.use {
        consumo.start()
        try {
            if (caso in bloqueio) {
                check(capturado.await(5, TimeUnit.SECONDS))
                check(servidor.corpoPendente.await(5, TimeUnit.SECONDS))
                val antes = System.nanoTime()
                inicioCancelamento = antes
                val fechar = if (caso == "fechar_depois") Thread {
                    try { fonte.close() } catch (e: Throwable) { problema.set(e) }
                }.apply { isDaemon = true; start() } else null
                if (fechar == null) consumo.interrupt()
                try {
                    check(termino.await(2, TimeUnit.SECONDS))
                    tempoCancelamento = encerrou - antes
                } finally { servidor.continuar.countDown() }
                fechar?.join(3000)
                check(fechar?.isAlive != true)
            }
            consumo.join(12_000)
            check(!consumo.isAlive)
        } finally {
            servidor.continuar.countDown()
            repeat(3) { fonte.close() }
            if (caso in bloqueio) esperaFechamento = System.nanoTime() - inicioCancelamento
        }
        conferirOrcamento()
        check(PontosDeTeste.executores.all { it.awaitTermination(5, TimeUnit.SECONDS) })
    }
    val erro = problema.get()
    if (erro != null && erro !is IOException) throw erro
    check(eventos.abertos == eventos.encerrados && eventos.bytes == lidos.toLong())
    check(servidor.outra.get() == 0)
    val passos = Observador.esperas.sumOf { it.prefixo }
    val estado = when (caso) {
        in regulares -> {
            check(erro == null && lidos == limite)
            if (caso in setOf("sem_etag", "fraca")) check(passos == 0) else check(passos >= P)
            if (caso == "retry_antes") check(servidor.alvo.get() == 2)
            "ok"
        }
        in bloqueio -> {
            check(erro is InterruptedIOException && tempoCancelamento > 0L && servidor.alvo.get() == 1)
            val esperado = if (caso == "interromper_antes") 0 else P
            check(lidos == sonda + esperado && passos == esperado)
            "cancelado"
        }
        "truncada" -> {
            check(erro is IOException && lidos == sonda + P && passos == P && servidor.alvo.get() == 1)
            "rejeitado"
        }
        "mudou_seguinte" -> {
            check(erro is IOException && lidos in (sonda + P)..(sonda + 4*M))
            check(passos >= P && servidor.alvo.get() == 1)
            "rejeitado"
        }
        else -> {
            check(erro is IOException && lidos <= sonda && passos == 0)
            if (caso in mudaPedido) check(servidor.pedidos.get() == if (caso == "sonda_trocada") 2 else 1)
            if (caso == "retry_mudou") check(servidor.alvo.get() == 2)
            "rejeitado"
        }
    }
    return listOf(caso, estado, erro?.javaClass?.simpleName ?: "nenhum", sonda, lidos,
        passos, servidor.pedidos.get(), servidor.alvo.get(), servidor.outra.get(),
        eventos.abertos, eventos.encerrados, MediaHttpBudget.active(), MediaHttpBudget.available(),
        tempoCancelamento, esperaFechamento, PontosDeTeste.executores.size).joinToString(",")
}

fun main(args: Array<String>) {
    check(args.isEmpty())
    val casos = listOf("inteiro", "sem_etag", "fraca", "curta", "retry_antes", "retry_mudou",
        "mudou", "perdeu", "duplicou", "sonda_trocada", "url", "pedido", "redirecionou",
        "inteira200", "invalida416", "offset", "fim", "excesso", "total", "comprimento",
        "codificada", "multipart", "truncada", "interromper_antes", "interromper_depois", "fechar_depois",
        "fraca_depois", "com_icy", "duplicou_faixa", "mudou_seguinte")
    println("rodada,caso,estado,erro,sonda,bytes,prefixo,gets,primeiro,outra,iniciadas,encerradas,ativos,vagas,cancelamento_ns,espera_fechamento_ns,executores")
    for (rodada in 1..2) {
        for (c in if (rodada == 1) casos else casos.reversed()) {
            System.err.println("Controle $rodada $c")
            println("$rodada," + exercitar(c))
        }
    }
}
