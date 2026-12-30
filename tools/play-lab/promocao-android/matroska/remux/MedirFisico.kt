package space.nuvio.nativelegacy

import androidx.media3.datasource.DefaultHttpDataSource
import java.io.DataInputStream
import java.io.File
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit

internal object Midia {
    private val nome = System.getProperty("lab.arquivo").also { check(it in listOf("final", "frente")) }
    private val conteudo = File("$nome.mkv").readBytes()
    private val layout = DataInputStream(File("$nome.layout").inputStream()).use { f ->
        LongArray(50) { f.readLong() }
    }
    val total = layout[0]
    val cues = layout[1]
    val clusters = layout.copyOfRange(2, 50)

    init {
        check(total == conteudo.size.toLong())
        check(pacote(cues, 4).contentEquals(byteArrayOf(0x1c, 0x53, 0xbb.toByte(), 0x6b)))
        for (p in clusters) check(pacote(p, 4).contentEquals(byteArrayOf(0x1f, 0x43, 0xb6.toByte(), 0x75)))
    }
    fun pacote(inicio: Long, n: Int) = conteudo.copyOfRange(inicio.toInt(), inicio.toInt() + n)
}

private fun ensaio(atraso: Int, adotar: Boolean): String {
    val servidor = Servidor(atraso * 1_000_000L, if (adotar) 1 else 0)
    val http = DefaultHttpDataSource.Factory().setConnectTimeoutMs(3000).setReadTimeoutMs(5000)
    val preparo = HttpPreparo(http, MediaHttpBudget::tryAcquirePreload) { error("vaga") }
    val rede = ParaleloDataSource.Factory(null, emptyMap(), http)
    val origem = OrigemPlayer(if (adotar) preparo else rede, CargaPlayer(), true)
    val leitor = origem.createDataSource()
    val fila = Executors.newSingleThreadExecutor()
    val ex = ExtracaoFisica()
    var inicio = 0L
    try {
        val carga = fila.submit {
            if (!adotar) inicio = System.nanoTime()
            ex.ler(leitor, servidor.uri, Midia.total, Midia.clusters)
        }
        if (adotar) {
            check(servidor.chegou.await(6, TimeUnit.SECONDS))
            aguardar(servidor.pedidos.first().instante + servidor.atraso / 2)
            inicio = System.nanoTime()
            check(preparo.adotar())
            publicar(origem, pronto = false, bufferMs = 0L, episodio = false, pausaPedida = false, limitedSession = false)
            origem.fabrica = rede
            servidor.promotora.countDown()
        }
        carga.get(18, TimeUnit.SECONDS)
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
    check(MediaHttpBudget.peak() <= MediaHttpBudget.LIMIT && servidor.erros.get() == 0)
    val pedidos = servidor.pedidos.sortedBy { it.instante }
    return ex.marcos.mapIndexed { i, m ->
        val desde = if (i == 0) inicio else m.inicio
        val corte = ex.marcos.getOrNull(i + 1)?.inicio ?: Long.MAX_VALUE
        val bloco = pedidos.filter { it.instante >= m.inicio && it.instante < corte }
        val antes = bloco.filter { it.instante <= m.fim }
        check(antes.isNotEmpty())
        val escritos = antes.sumOf { p -> p.escritas.lastOrNull { it.first <= m.fim }?.second ?: 0L }
        listOf(Midia.total, Midia.cues, Midia.clusters.first(), m.alvo, m.posicao, m.mapaUs,
            if (i == 0) inicio - pedidos.first().instante else 0L,
            m.primeira - desde, m.fim - desde, m.bytes, m.pts, m.quadro.size, m.hash(),
            m.saltos.size, m.saltos.joinToString("_").ifEmpty { "-" },
            m.consumos.joinToString("_").ifEmpty { "-" },
            antes.size, escritos, bloco.size, bloco.sumOf { it.enviados },
            antes.joinToString("_") { "${it.inicio}-${it.fim}" }).joinToString(",")
    }.joinToString(";")
}

fun main() {
    check(Midia.total > 0)
    while (true) {
        val (atraso, tipo) = (readLine() ?: return).split(' ')
        println(ensaio(atraso.toInt(), tipo == "abertura"))
    }
}
