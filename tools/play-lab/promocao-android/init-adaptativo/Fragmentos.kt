package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.common.DataReader
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultHttpDataSource
import androidx.media3.datasource.HttpDataSource
import java.io.ByteArrayOutputStream
import java.io.File
import java.io.IOException
import java.io.PrintWriter

private fun resultado(fn: () -> Unit): String {
    try {
        fn()
        return "eof"
    } catch (e: IOException) {
        val http = generateSequence<Throwable>(e) { it.cause }.take(12)
            .filterIsInstance<HttpDataSource.InvalidResponseCodeException>().firstOrNull()
        return if (http == null) e.javaClass.simpleName else "http" + http.responseCode
    }
}

private fun avaliar(id: Int, trilha: String, corpo: ByteArray, alvo: String, etapa: String,
                    linhas: PrintWriter, pedidos: PrintWriter) {
    check(MediaHttpBudget.active() == 0)
    redeLivre = 1L
    val caso = Caso(alvo, "ficha", etapa, real = corpo)
    val http = DefaultHttpDataSource.Factory().setAllowCrossProtocolRedirects(true)
        .setConnectTimeoutMs(15000).setReadTimeoutMs(20000)
    val antes = HttpPreparo(http, MediaHttpBudget::tryAcquirePreload) { error("sem vaga") }
    val carga = CargaPlayer()
    val origem = OrigemPlayer(antes, carga, false)
    origem.fichaDoInicio = true
    val recursos = RecursosProva(origem, carga) { ParaleloDataSource.Factory(null, emptyMap(), http) }
    val fabrica = LivePlaylistDataSource.Factory(origem, http)
    val cliente = fabrica.createDataSource()
    val eventos = Eventos()
    cliente.addTransferListener(eventos)
    val extraido = ByteArrayOutputStream()
    val restaurado = ByteArrayOutputStream()
    var marco = -1
    var reservas = -1
    var aposUltimo = 0
    var tamanhoProximo = 0
    var chamadas = 0
    var reentrada = "-"
    var reinicio = "-"
    var aposErro = 0
    var aposReentrada = 0
    var formato = "-"
    var formatos = 0
    var posicao = 0L
    var fim = "-"
    fun adotar() {
        check(marco < 0)
        marco = extraido.size()
        reservas = MediaHttpBudget.active()
        check(antes.adotar())
        publicar(origem, false, 0L)
        recursos.promover(2L)
    }
    val servidor = Servidor(caso) { error("controle GET não utilizado") }
    servidor.use {
        val spec = DataSpec.Builder().setUri(servidor.uri).setPosition(caso.posicao.toLong())
            .setLength(caso.comprimento.toLong()).build()
        val leitor = DataReader { b, o, n ->
            chamadas++
            if (extraido.size() == corpo.size) {
                aposUltimo++
                if (tamanhoProximo == 0) tamanhoProximo = n
            }
            // A leitura do extrator decide a quantidade e o próximo acesso.
            // Nenhuma divisão artificial, seek extra ou leitura após EOF.
            val lidos = cliente.read(b, o, n)
            if (lidos > 0) {
                extraido.write(b, o, lidos)
                if (etapa == "primeira" && marco < 0 ||
                    etapa == "completo" && extraido.size() == corpo.size && marco < 0) adotar()
            }
            lidos
        }
        ExtratorInit().use { ex ->
            fim = resultado {
                try {
                    val tamanho = cliente.open(spec)
                    if (etapa == "aberto") adotar()
                    ex.ler(leitor, spec.position, tamanho)
                    if (etapa == "depois") adotar()
                } finally {
                    cliente.close()
                }
            }
            formato = ex.mime
            formatos = ex.formatos
            posicao = ex.posicao
            aposErro = servidor.registros.size
            if (fim == "http416") {
                // Diagnóstico separado. A aplicação não ganha este retry automático.
                val continuacao = spec.subrange(posicao - spec.position)
                reentrada = resultado {
                    try {
                        val tamanho = cliente.open(continuacao)
                        ex.ler(cliente, continuacao.position, tamanho)
                    } finally { cliente.close() }
                }
                aposReentrada = servidor.registros.size
                ExtratorInit().use { novo ->
                    reinicio = resultado {
                        try {
                            val tamanho = cliente.open(spec)
                            novo.ler(DataReader { b, o, n ->
                                val r = cliente.read(b, o, n)
                                if (r > 0) restaurado.write(b, o, r)
                                r
                            }, spec.position, tamanho)
                            check(novo.mime == formato)
                        } finally { cliente.close() }
                    }
                }
            }
        }
    }
    val origemBytes = extraido.toByteArray()
    val reinicioBytes = restaurado.toByteArray()
    check(origemBytes.contentEquals(corpo))
    if (reinicio == "eof") check(reinicioBytes.contentEquals(corpo))
    linhas.println(listOf(id, trilha, alvo, etapa, marco, reservas, chamadas, aposUltimo,
        tamanhoProximo, extraido.size(), hash(origemBytes), formato, formatos, posicao,
        fim, aposErro, reentrada, aposReentrada, reinicio, servidor.registros.size,
        restaurado.size(), hash(reinicioBytes), eventos.iniciando, eventos.iniciadas,
        eventos.encerradas, eventos.trafego, MediaHttpBudget.active()).joinToString(","))
    for (linha in servidor.registros) pedidos.println(id.toString() + "," + linha)
}

fun main(args: Array<String>) {
    check(args.size == 2)
    val pasta = File(args[0])
    val destino = File(args[1])
    check(!File(destino, "extrator.csv").exists())
    var n = 0
    File(destino, "extrator.csv").printWriter().use { linhas ->
        File(destino, "http_extrator.csv").printWriter().use { http ->
            linhas.println("id,trilha,recurso,etapa,marco,reservas,chamadas,apos_ultimo,proximo_pedido,lidos,sha256,mime,formatos,posicao,fim,gets,reentrada,acumulado,reinicio,total_gets,reler,sha_reler,iniciando,iniciadas,encerradas,trafego,vagas_fim")
            http.println("id,ordem,faixa,status,inicio,fim_exclusivo,total,oferta")
            for (trilha in listOf("video", "audio")) {
                val initBytes = File(pasta, trilha + ".init").readBytes()
                for (nome in listOf("mp4", "m4s", "faixa_mp4", "faixa_m4s")) {
                    for (etapa in listOf("sem", "aberto", "primeira", "completo", "depois")) {
                        avaliar(++n, trilha, initBytes, nome, etapa, linhas, http)
                    }
                }
            }
        }
    }
    println("FragmentedMp4Extractor casos=" + n)
}
