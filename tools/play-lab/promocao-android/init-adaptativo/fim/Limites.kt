package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.datasource.*
import java.io.*
import java.net.*
import java.util.concurrent.CopyOnWriteArrayList
import kotlin.concurrent.thread

private val corpo = ByteArray(828) { ((it * 73 + 41) % 251).toByte() }

private fun limite(nome: String): String {
    val prefixo = if (nome == "redirecionado") "/origem.mp4" else
        if (nome == "m4s") "/init.m4s" else "/init.mp4"
    val inicial = if (nome in listOf("faixa", "parcial", "total_invalido", "sem_total")) 1 else 0
    val marco = if (nome in listOf("parcial", "truncado", "penultimo")) {
        if (nome == "penultimo") 827 else 414
    } else 828
    val ss = ServerSocket(0, 6, InetAddress.getByName("127.0.0.1"))
    val log = CopyOnWriteArrayList<String>()
    val erros = CopyOnWriteArrayList<Throwable>()
    val fio = thread(isDaemon = true) {
        while (!ss.isClosed) {
            val socket = try { ss.accept() } catch (e: IOException) {
                if (!ss.isClosed) erros.add(e)
                break
            }
            try { socket.use {
                socket.soTimeout = 2400
                val r = socket.getInputStream().bufferedReader()
                val cab = generateSequence { r.readLine() }.takeWhile { it.isNotEmpty() }.toList()
                val caminho = cab.first().split(" ")[1]
                val out = socket.getOutputStream()
                fun linha(v: String) = out.write((v + "\r\n").toByteArray(Charsets.US_ASCII))
                if (caminho == "/origem.mp4") {
                    log.add("302")
                    linha("HTTP/1.1 302 Found")
                    linha("Location: /init.mp4")
                    linha("Content-Length: 0")
                    linha("Connection: close\r\n")
                    return@use
                }
                check(caminho in listOf("/init.mp4", "/init.m4s"))
                val range = cab.firstOrNull { it.startsWith("Range:", true) }?.substringAfter("bytes=")
                val de = range?.substringBefore('-')?.toInt() ?: 0
                val primeira = log.none { it != "302" }
                val ate = if (primeira && nome in listOf("parcial", "parcial_zero")) 414 else corpo.size
                val n = (ate - de).coerceAtLeast(0)
                val codigo = if (de >= corpo.size) 416 else
                    if (range != null || nome == "parcial_zero") 206 else 200
                log.add("$codigo@$de")
                when(codigo) {
                    416 -> {
                        linha("HTTP/1.1 416 Range Not Satisfiable")
                        linha("Content-Range: bytes */828")
                    }
                    206 -> {
                        linha("HTTP/1.1 206 Partial Content")
                        val t = when(nome) {
                            "total_invalido" -> "827"
                            "sem_total" -> "*"
                            else -> "828"
                        }
                        linha("Content-Range: bytes $de-" + (ate - 1) + "/" + t)
                    }
                    else -> linha("HTTP/1.1 200 OK")
                }
                if (!primeira || nome != "sem_tamanho") linha("Content-Length: $n")
                if (nome != "sem_alcance") linha("Accept-Ranges: bytes")
                val tipo = when(nome) {
                    "audio", "audio_progressivo" -> "audio/mp4; codecs=mp4a.40.2"
                    "html" -> "text/html"
                    "binario" -> "application/octet-stream"
                    else -> "video/mp4"
                }
                linha("Content-Type: $tipo")
                if (nome == "vary") linha("Vary: *")
                if (nome == "codificado") linha("Content-Encoding: br")
                if (nome == "duplicado" && primeira) linha("Content-Length: $n")
                linha("Connection: close\r\n")
                if (n > 0) out.write(corpo, de, if (nome == "truncado" && primeira) 414 else n)
            } } catch (e: Throwable) { erros.add(e); break }
        }
    }
    redeLivre = 1L
    val http = DefaultHttpDataSource.Factory().setConnectTimeoutMs(1500).setReadTimeoutMs(2500)
    val preparo = HttpPreparo(http, MediaHttpBudget::tryAcquirePreload) { error("ocupado") }
    val carga = CargaPlayer()
    val progressivo = nome.endsWith("progressivo")
    val origem = OrigemPlayer(if (nome == "cache") DataSource.Factory { preparo.createDataSource() } else preparo,
        carga, progressivo)
    val cliente = LivePlaylistDataSource.Factory(origem, http).createDataSource()
    val eventos = Eventos()
    cliente.addTransferListener(eventos)
    val dados = ByteArrayOutputStream()
    val spec = DataSpec.Builder().setUri(Uri.parse("http://127.0.0.1:" + ss.localPort + prefixo))
        .setPosition(inicial.toLong()).build()
    val bloco = ByteArray(1024)
    val limite = if (nome == "parcial_zero") 414 else if (nome == "audio_progressivo") 0 else marco
    var tamanho = -2L
    var fim = "eof"
    try {
        tamanho = cliente.open(spec)
        while (inicial + dados.size() < limite) {
            val n = cliente.read(bloco, 0, limite - inicial - dados.size())
            check(n > 0)
            dados.write(bloco, 0, n)
        }
        check(MediaHttpBudget.active() == 1)
        check(preparo.adotar())
        publicar(origem, false, 0L)
        RecursosProva(origem, carga) { ParaleloDataSource.Factory(null, emptyMap(), http) }.promover(2L)
        if (nome == "rede") redeLivre = 2L
        if (nome == "cancelado") carga.cancelada = true
        check(nome == "cancelado" || cliente.read(bloco, 0, 0) == 0)
        while (true) {
            val n = cliente.read(bloco, 0, bloco.size)
            if (n == C.RESULT_END_OF_INPUT) break
            check(n > 0 && dados.size() + inicial + n <= 828)
            dados.write(bloco, 0, n)
        }
    } catch (e: IOException) {
        val code = generateSequence<Throwable>(e) { it.cause }.take(10)
            .filterIsInstance<HttpDataSource.InvalidResponseCodeException>().firstOrNull()?.responseCode
        fim = if (code == null) e.javaClass.simpleName else "http$code"
    } finally {
        try { cliente.close() } finally {
            ss.close()
            fio.join(3000)
            redeLivre = 1L
        }
    }
    if (erros.isNotEmpty()) throw erros.first()
    check(!fio.isAlive && MediaHttpBudget.active() == 0)
    check(eventos.iniciadas == eventos.encerradas && eventos.trafego == dados.size())
    return listOf(nome, inicial, limite, tamanho, dados.size(), hash(dados.toByteArray()), fim,
        log.joinToString("|"), eventos.iniciadas, eventos.encerradas, eventos.trafego,
        MediaHttpBudget.active()).joinToString(",")
}

fun main(args: Array<String>) {
    val controles = listOf("video", "audio", "binario", "faixa", "parcial", "parcial_zero", "sem_tamanho",
        "total_invalido", "sem_total", "duplicado", "sem_alcance", "vary", "codificado", "html", "redirecionado",
        "rede", "cache", "progressivo", "audio_progressivo", "m4s", "truncado", "penultimo", "cancelado")
    File(args.single(), "limites.csv").printWriter().use { out ->
        out.println("controle,inicio,marca,aberto,lidos,sha256,fim,http,iniciadas,encerradas,trafego,reservas")
        for (nome in controles) out.println(limite(nome))
    }
    println("Controles HTTP " + controles.size)
}
