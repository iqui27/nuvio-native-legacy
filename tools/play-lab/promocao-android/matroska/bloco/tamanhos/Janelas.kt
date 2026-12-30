package space.nuvio.nativelegacy

import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultHttpDataSource
import java.security.MessageDigest

/** Faixas explícitas em miolo e cauda. A mesma origem é usada para comparar cada byte. */
private fun janela(mib: Int, cauda: Boolean, tamanho: Int) {
    Observador.reiniciar(mib.toString())
    val pos = if (cauda) Midia.total - tamanho else 1_600_019L
    check(pos > 0 && pos + tamanho <= Midia.total)
    val payload = ByteArray(tamanho)
    val eventos = Eventos()
    val servidor = ServidorBloco(64, 0, "janela")
    servidor.use {
        val http = DefaultHttpDataSource.Factory().setConnectTimeoutMs(3000).setReadTimeoutMs(5000)
        val fabrica = ParaleloDataSource.Factory(null, emptyMap(), http)
        val fonte = OrigemPlayer(fabrica, CargaPlayer(), true).createDataSource().also {
            it.addTransferListener(eventos)
        }
        val pedido = DataSpec.Builder().setUri(servidor.uri).setPosition(pos).setLength(tamanho.toLong())
            .setFlags(DataSpec.FLAG_DONT_CACHE_IF_LENGTH_UNKNOWN or DataSpec.FLAG_ALLOW_CACHE_FRAGMENTATION)
            .setHttpRequestHeaders(mapOf("Icy-MetaData" to "1")).build()
        try {
            check(fonte.open(pedido) == tamanho.toLong())
            check(fonte.read(payload, 0, 0) == 0)
            var lidos = 0
            while (lidos < tamanho) {
                val pedir = minOf(65_521, tamanho - lidos)
                val n = fonte.read(payload, lidos, pedir)
                check(n in 1..pedir)
                lidos += n
            }
            check(fonte.read(ByteArray(1), 0, 1) == -1)
        } finally {
            fonte.close()
        }
        conferirOrcamento()
    }
    conferirOrcamento()
    check(eventos.abertos == 1 && eventos.encerrados == 1 && eventos.bytes == tamanho.toLong())
    Midia.conferir(pos.toInt(), payload)
    val hash = MessageDigest.getInstance("SHA-256").digest(payload).joinToString("") { "%02x".format(it) }
    val pedidos = servidor.pedidos.sortedBy { it.instante }
    val faixas = pedidos.joinToString("_") {
        check(it.servidoAte == it.fim && it.inicio >= pos && it.fim < pos + tamanho)
        listOf(it.inicio, it.fim, it.enviados).joinToString("-")
    }
    println(listOf(mib, if (cauda) "cauda" else "miolo", pos, tamanho, Midia.total, hash, pedidos.size,
        pedidos.sumOf { it.enviados }, pedidos.maxOf { it.ativos }, MediaHttpBudget.available(),
        eventos.bytes, Observador.esperas.size, faixas).joinToString(","))
}

fun main(args: Array<String>) {
    check(args.isEmpty())
    val m = 1 shl 20
    val tamanhos = listOf(4096, m/4, m/4 + 1, m - 1, m, m + 1, 2*m, 2*m + 1, 4*m, 4*m + 1, 8*m, 8*m + 1)
    println("mib,caso,pos,tamanho,total,sha256,gets,escritos,pico,vagas,bytes_eventos,contatos,faixas")
    for (n in tamanhos) for (cauda in listOf(false, true)) for (mib in listOf(4, 2, 1)) janela(mib, cauda, n)
}
