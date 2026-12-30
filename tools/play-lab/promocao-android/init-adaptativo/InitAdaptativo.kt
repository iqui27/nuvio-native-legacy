package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.common.DataReader
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultHttpDataSource
import androidx.media3.datasource.HttpDataSource
import androidx.media3.datasource.TransferListener
import androidx.media3.extractor.DefaultExtractorInput
import java.io.ByteArrayOutputStream
import java.io.Closeable
import java.io.File
import java.io.IOException
import java.io.InterruptedIOException
import java.net.InetAddress
import java.net.ServerSocket
import java.net.Socket
import java.security.MessageDigest
import java.util.concurrent.CopyOnWriteArrayList
import java.util.concurrent.atomic.AtomicReference
import kotlin.concurrent.thread

// A carga não é decodificada. Cada URI de inicialização devolve os mesmos 828
// bytes úteis. A faixa reserva sentinelas antes e depois para acusar estouro.
private val blocoInit = ByteArray(828) { ((it * 73 + 41) % 251).toByte() }
internal fun hash(b: ByteArray) = MessageDigest.getInstance("SHA-256").digest(b)
    .joinToString("") { "%02x".format(it.toInt() and 255) }

internal data class Caso(val nome: String, val acao: String, val etapa: String,
                        val leitor: String = "entrada", val corte: Boolean = false, val real: ByteArray? = null) {
    val faixa = nome.startsWith("faixa")
    val lista = nome == "m3u8" || nome == "mpd"
    val caminho = (if (faixa) "/unico." else "/init.") + nome.substringAfter('_')
    val tipo = when(nome) {
        "mpd" -> "application/dash+xml"
        "m3u8" -> "application/vnd.apple.mpegurl"
        else -> "video/mp4"
    }
    val dados = real ?: when (nome) {
        "mpd" -> """<MPD type="static" xmlns="urn:mpeg:dash:schema:mpd:2011"><Period/></MPD>""".toByteArray()
        "m3u8" -> ("#EXTM3U\n#EXT-X-VERSION:7\n#EXT-X-TARGETDURATION:2\n#EXT-X-PLAYLIST-TYPE:VOD\n" +
             "#EXT-X-MAP:URI=\"init.mp4\"\n#EXTINF:2,\nparte.m4s\n#EXT-X-ENDLIST\n").toByteArray()
        else -> blocoInit
    }
    val recurso = if (faixa) ByteArray(19) { 3 } + dados + ByteArray(37) { 7 } else dados
    val posicao = if (acao == "http_eof" || acao == "frio_eof") recurso.size else if (faixa) 19 else 0
    val comprimento = if (faixa) dados.size else -1
    val marco = when (etapa) {
        "meio" -> dados.size / 2
        "penultimo" -> dados.size - 1
        "completo" -> dados.size
        else -> 0
    }
}

private fun casos(): List<Caso> = buildList {
    for (n in listOf("mp4", "m4s", "faixa_mp4", "faixa_m4s")) {
        add(Caso(n, "frio", "sem"))
        add(Caso(n, "ficha", "sem"))
        for (j in listOf("get", "aberto", "meio", "penultimo", "completo"))
            add(Caso(n, "ficha", j))
        for (j in listOf("aberto", "completo"))
            add(Caso(n, "proximo", j))
        for (j in listOf("antes", "get", "aberto", "meio", "completo"))
            add(Caso(n, "cancelar", j))
        for (j in listOf("sem", "aberto", "meio"))
            add(Caso(n, "ficha", j, corte = true))
        add(Caso(n, "ficha", "completo", "direto"))
        add(Caso(n, "ficha", "aberto", "direto"))
    }
    for (n in listOf("mp4", "m4s")) {
        add(Caso(n, "http_eof", "sem"))
        add(Caso(n, "frio_eof", "sem"))
    }
    for (n in listOf("m3u8", "mpd")) {
        for (j in listOf("get", "aberto")) add(Caso(n, "ficha", j))
    }
}

internal class Eventos : TransferListener {
    var iniciando = 0
    var iniciadas = 0
    var encerradas = 0
    var trafego = 0
    override fun onTransferInitializing(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) { iniciando++ }
    override fun onTransferStart(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) { iniciadas++ }
    override fun onTransferEnd(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) { encerradas++ }
    override fun onBytesTransferred(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean, bytesTransferred: Int) {
        trafego += bytesTransferred
    }
}

// Uma resposta por conexão, sem proxies, destinos externos, redirects ou rede compartilhada.
internal class Servidor(val caso: Caso, val gatilho: () -> Unit) : Closeable {
    private val ss = ServerSocket(0, 4, InetAddress.getByName("127.0.0.1"))
    val uri = Uri.parse("http://127.0.0.1:" + ss.localPort + caso.caminho)
    val registros = CopyOnWriteArrayList<String>()
    val falha = AtomicReference<Throwable?>(null)
    private val fio = thread(isDaemon = true, name = "origem-loopback") {
        while (!ss.isClosed) {
            val socket = try { ss.accept() } catch (e: IOException) {
                if (!ss.isClosed) falha.compareAndSet(null, e)
                break
            }
            try { socket.use { responder(it) } }
            catch (e: Throwable) { falha.compareAndSet(null, e); break }
        }
    }
    private fun responder(socket: Socket) {
        socket.soTimeout = 3000
        val entrada = socket.getInputStream().bufferedReader(Charsets.US_ASCII)
        val cab = generateSequence { entrada.readLine() }.takeWhile { it.isNotEmpty() }.toList()
        val recebido = cab.first().split(" ")
        check(recebido[0] == "GET" && recebido[1] in setOf(caso.caminho, caso.caminho + "?trilha=audio"))
        val faixa = cab.singleOrNull { it.startsWith("Range:", true) }?.substringAfter("bytes=")
        val inicio = faixa?.substringBefore('-')?.toInt() ?: 0
        val pedido = faixa?.substringAfter('-')?.toIntOrNull() ?: -1
        val tamanho = caso.recurso.size
        val codigo = if (inicio >= tamanho) 416 else if (faixa != null) 206 else 200
        val fim = minOf(if (pedido >= 0) pedido + 1 else tamanho, tamanho)
        val n = (fim - inicio).coerceAtLeast(0)
        val limite = if (caso.corte) caso.posicao + caso.dados.size / 2 else tamanho
        val envio = (minOf(fim, limite) - inicio).coerceAtLeast(0)
        val id = registros.size + 1
        check(id <= 5)
        registros.add(listOf(id, faixa ?: "inteiro", codigo, inicio, fim, tamanho, envio).joinToString(","))
        // A conexão original já está reservada. O cliente ainda espera os cabeçalhos.
        if (id == 1 && caso.etapa == "get") gatilho()
        val linha = when (codigo) {
            416 -> "416 Range Not Satisfiable\r\nContent-Range: bytes */" + tamanho
            206 -> "206 Partial Content\r\nContent-Range: bytes " + inicio + "-" + (fim - 1) + "/" + tamanho
            else -> "200 OK"
        }
        val cabecalho = "HTTP/1.1 " + linha + "\r\nContent-Length: " + n + "\r\nContent-Type: " +
            caso.tipo + "\r\nAccept-Ranges: bytes\r\nConnection: close\r\n\r\n"
        val saida = socket.getOutputStream()
        // Cliente pode fechar a resposta na troca. Registro é a oferta, não bytes consumidos.
        try {
            saida.write(cabecalho.toByteArray(Charsets.US_ASCII))
            if (envio > 0) saida.write(caso.recurso, inicio, envio)
            saida.flush()
        } catch (e: IOException) {
            if (id != 1 || caso.etapa == "sem") throw e
        }
    }
    override fun close() {
        ss.close()
        fio.join(3500)
        check(!fio.isAlive)
        falha.get()?.let { throw it }
    }
}

private fun medir(id: Int, caso: Caso, registro: (String) -> Unit, httpLinha: (String) -> Unit) {
    check(MediaHttpBudget.active() == 0)
    redeLivre = 1L
    val http = DefaultHttpDataSource.Factory().setAllowCrossProtocolRedirects(true)
        .setConnectTimeoutMs(15000).setReadTimeoutMs(20000)
    val antes = HttpPreparo(http, MediaHttpBudget::tryAcquirePreload) { error("sem vaga") }
    val fria = caso.acao == "frio" || caso.acao == "frio_eof"
    val base = caso.acao == "http_eof"
    val carga = CargaPlayer().also { it.adotada = fria || base }
    val reproduzir = { _: Long -> ParaleloDataSource.Factory(null, emptyMap(), http) }
    val origem = OrigemPlayer(if (fria) reproduzir(1L) else antes, carga, false)
    origem.fichaDoInicio = !fria && !base && caso.acao != "proximo"
    val recursos = RecursosProva(origem, carga, reproduzir)
    val cliente = if (base) http.createDataSource() else
        LivePlaylistDataSource.Factory(origem, http).createDataSource()
    val eventos = Eventos()
    cliente.addTransferListener(eventos)
    val bytes = ByteArrayOutputStream()
    var marco = -1
    var vagas = -1
    var aberto = -2L
    var status = "sem_resultado"
    var causa = "-"
    var codigo = 0
    var leituras = 0
    fun sinal() {
        check(marco < 0)
        marco = bytes.size()
        vagas = MediaHttpBudget.active()
        if (caso.acao == "cancelar") carga.cancelada = true
        else {
            check(antes.adotar())
            publicar(origem, caso.acao == "proximo", 0L)
            recursos.promover(2L)
        }
    }
    val avisado = java.util.concurrent.CountDownLatch(1)
    val servidor = Servidor(caso) { sinal(); avisado.countDown() }
    servidor.use {
        val spec = DataSpec.Builder().setUri(servidor.uri).setPosition(caso.posicao.toLong())
            .setLength(caso.comprimento.toLong())
            .setFlags(if (caso.lista) DataSpec.FLAG_ALLOW_GZIP else 0).build()
        try {
            if (caso.etapa == "antes") sinal()
            aberto = cliente.open(spec)
            if (caso.etapa == "get") check(avisado.await(3, java.util.concurrent.TimeUnit.SECONDS))
            val contador = DataReader { b, o, n -> leituras++; cliente.read(b, o, n) }
            val leitor: DataReader = if (caso.leitor == "direto") contador else
                DefaultExtractorInput(contador, spec.position, if (aberto < 0) aberto else spec.position + aberto)
            if (caso.etapa == "aberto") sinal()
            val bloco = ByteArray(4096)
            while (true) {
                check(leituras < 4000 && bytes.size() <= caso.dados.size)
                val pendente = caso.marco - bytes.size()
                val pedir = if (marco < 0 && pendente > 0) minOf(bloco.size, pendente) else bloco.size
                val lidos = leitor.read(bloco, 0, pedir)
                if (lidos == C.RESULT_END_OF_INPUT) {
                    status = if (bytes.size() == caso.dados.size || caso.acao.endsWith("_eof")) "eof" else "eof_curto"
                    break
                }
                check(lidos in 1..pedir)
                bytes.write(bloco, 0, lidos)
                if (caso.marco > 0 && marco < 0 && bytes.size() == caso.marco) sinal()
            }
        } catch (e: IOException) {
            val causas = generateSequence<Throwable>(e) { it.cause }.take(12).toList()
            codigo = causas.filterIsInstance<HttpDataSource.InvalidResponseCodeException>().firstOrNull()?.responseCode ?: 0
            causa = e.javaClass.simpleName
            status = when {
                codigo != 0 -> "http"
                e is InterruptedIOException && carga.cancelada -> "cancelado"
                else -> "io"
            }
        } finally {
            cliente.close()
        }
    }
    val corpo = bytes.toByteArray()
    check(corpo.contentEquals(caso.dados.copyOfRange(0, corpo.size)))
    registro(listOf(id, caso.nome, caso.acao, caso.etapa, caso.leitor, if (caso.corte) 1 else 0,
            caso.posicao, caso.comprimento, aberto, marco, vagas, corpo.size, hash(corpo), status, causa, codigo,
            leituras, servidor.registros.size, eventos.iniciando, eventos.iniciadas, eventos.encerradas,
            eventos.trafego, MediaHttpBudget.active()).joinToString(","))
    for (linha in servidor.registros) httpLinha(id.toString() + "," + linha)
}


// Duas filas HTTP sob o mesmo HttpPreparo. A segunda abre enquanto a primeira
// segura sua reserva ou após o seu close. Não simulamos o escalonador do ExoPlayer.
private fun sobreposicao(ordem: String): String {
    check(MediaHttpBudget.active() == 0)
    redeLivre = 1L
    val http = DefaultHttpDataSource.Factory().setAllowCrossProtocolRedirects(true)
    var recusas = 0
    val antes = HttpPreparo(http, MediaHttpBudget::tryAcquirePreload) { recusas++ }
    val carga = CargaPlayer()
    val origem = OrigemPlayer(antes, carga, false)
    origem.fichaDoInicio = true
    val recursos = RecursosProva(origem, carga) { ParaleloDataSource.Factory(null, emptyMap(), http) }
    val fabrica = LivePlaylistDataSource.Factory(origem, http)
    val a = fabrica.createDataSource()
    val b = fabrica.createDataSource()
    val alvo = Caso("m4s", "ficha", "sem")
    var adotado = false
    var motivo = "-"
    var n1 = -2L
    var n2 = -2L
    var abertas = 0
    fun adotar() {
        adotado = antes.adotar()
        if (adotado) {
            publicar(origem, false, 0L)
            recursos.promover(2L)
        }
    }
    fun lerTudo(cliente: DataSource) {
        val bytes = ByteArrayOutputStream()
        val bloco = ByteArray(2048)
        while (true) {
            val n = cliente.read(bloco, 0, bloco.size)
            if (n == C.RESULT_END_OF_INPUT) break
            check(n > 0 && bytes.size() + n <= alvo.dados.size)
            bytes.write(bloco, 0, n)
        }
        check(bytes.toByteArray().contentEquals(alvo.dados))
    }
    val servidor = Servidor(alvo, {})
    servidor.use {
        val video = DataSpec.Builder().setUri(servidor.uri).build()
        val audio = video.buildUpon().setUri(Uri.parse(servidor.uri.toString() + "?trilha=audio")).build()
        try {
            n1 = a.open(video)
            if (ordem == "fechado") { lerTudo(a); a.close() }
            if (ordem == "apos_play") adotar()
            abertas = MediaHttpBudget.active()
            try { n2 = b.open(audio) }
            catch (e: InterruptedIOException) { motivo = e.javaClass.simpleName }
            if (ordem != "apos_play") adotar()
            if (adotado) {
                if (ordem != "fechado") lerTudo(a)
                lerTudo(b)
            }
        } finally {
            try { b.close() } finally { a.close() }
        }
    }
    return listOf(ordem, n1, abertas, n2, motivo, recusas, if (adotado) 1 else 0,
        servidor.registros.size, MediaHttpBudget.active()).joinToString(",")
}

fun main(args: Array<String>) {
    check(args.size == 1)
    val destino = File(args.single())
    check(destino.mkdir())
    File(destino, "eventos.csv").printWriter().use { eventos ->
        File(destino, "http.csv").printWriter().use { http ->
            eventos.println("id,recurso,acao,etapa,leitor,corte,posicao,comprimento,aberto,marco,vagas_marco,lidos,sha256,fim,causa,codigo,leituras,gets,iniciando,iniciadas,encerradas,trafego,vagas_fim")
            http.println("id,ordem,faixa,status,inicio,fim_exclusivo,total,oferta")
            for ((i, caso) in casos().withIndex()) medir(i + 1, caso, eventos::println, http::println)
        }
    }
    File(destino, "sobreposicao.csv").printWriter().use { pares ->
        pares.println("ordem,video,vagas_antes,audio,motivo,recusas,adotado,gets,vagas_fim")
        for (ordem in listOf("fechado", "sobreposto", "apos_play"))
            pares.println(sobreposicao(ordem))
    }
}
