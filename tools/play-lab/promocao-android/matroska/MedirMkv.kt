package space.nuvio.nativelegacy

import androidx.media3.datasource.DefaultHttpDataSource
import java.io.DataInputStream
import java.io.File
import java.util.concurrent.CountDownLatch
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit

// A Fixture consiste em um prefixo real, seis Void (cabeçalho e zeros) e Cues.
// Nem o arquivo em disco nem a JVM precisam materializar os 5 GiB de zeros.
internal object Midia {
    private val regioes = DataInputStream(File("trechos.bin").inputStream().buffered()).use { f ->
        List(f.readInt()) { f.readLong() to ByteArray(f.readInt()).also { f.readFully(it) } }
    }
    fun pacote(inicio: Long, n: Int): ByteArray {
        val saida = ByteArray(n)
        for ((pos, dados) in regioes) {
            val de = maxOf(inicio, pos)
            val ate = minOf(inicio + n, pos + dados.size)
            if (de < ate) dados.copyInto(saida, (de - inicio).toInt(), (de - pos).toInt(), (ate - pos).toInt())
        }
        return saida
    }
}

private fun ensaio(atraso: Int, tipo: String): String {
    val janela = when (tipo) {
        "abertura" -> 1
        "indice" -> 2
        "retorno" -> 3
        "lido", "frio" -> 0
        else -> error("janela")
    }
    val servidor = Servidor(atraso * 1_000_000L, janela)
    val http = DefaultHttpDataSource.Factory().setConnectTimeoutMs(3000).setReadTimeoutMs(5000)
    val preparo = HttpPreparo(http, MediaHttpBudget::tryAcquirePreload) { error("vaga") }
    val rede = ParaleloDataSource.Factory(null, emptyMap(), http)
    val origem = OrigemPlayer(if (tipo == "frio") rede else preparo, CargaPlayer(), true)
    val leitor = origem.createDataSource()
    val fila = Executors.newSingleThreadExecutor()
    val leitura = CountDownLatch(1)
    val adocao = CountDownLatch(1)
    val ex = Extracao()
    var inicio = 0L
    try {
        val carga = fila.submit {
            if (tipo == "frio") inicio = System.nanoTime()
            ex.ler(leitor, servidor.uri) {
                if (tipo == "lido") {
                    leitura.countDown()
                    check(adocao.await(5, TimeUnit.SECONDS))
                }
            }
        }
        if (tipo != "frio") {
            if (janela > 0) {
                check(servidor.chegou.await(6, TimeUnit.SECONDS))
                aguardar(servidor.pedidos[janela - 1].instante + servidor.atraso / 2)
            } else {
                check(leitura.await(6, TimeUnit.SECONDS))
            }
            inicio = System.nanoTime()
            check(preparo.adotar())
            publicar(origem, pronto = false, bufferMs = 0L, episodio = false, pausaPedida = false, limitedSession = false)
            origem.fabrica = rede
            adocao.countDown()
            servidor.promotora.countDown()
        }
        carga.get(15, TimeUnit.SECONDS)
    } finally {
        adocao.countDown()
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

    // Os logs de cada socket só são consultados após o término de todas as tarefas.
    val pedidos = servidor.pedidos.sortedBy { it.instante }
    val campos = mutableListOf<Any>(inicio - pedidos.first().instante, ex.cursor, ex.pos17)
    for (i in 0..2) {
        val ate = ex.fim[i]
        campos.addAll(listOf(ex.posicao[i], ex.pedido[i], ex.resposta[i], ex.primeira[i] - inicio,
            ex.chamadas[i], ex.lidos[i], ate - inicio, pedidos.count { it.instante <= ate },
            pedidos.sumOf { p -> p.escritas.lastOrNull { it.first <= ate }?.second ?: 0L }))
    }
    campos.addAll(listOf(ex.pts, ex.tamanho, ex.hash, pedidos.size, pedidos.sumOf { it.enviados },
        pedidos.filter { it.instante <= ex.fim[2] }.joinToString("_") { it.inicio.toString() }))
    return campos.joinToString(",")
}

fun main() {
    check(Midia.pacote(5_490_452_775L, 4).contentEquals(byteArrayOf(0x1c, 0x53, 0xbb.toByte(), 0x6b)))
    while (true) {
        val (atraso, tipo) = (readLine() ?: return).split(' ')
        println(ensaio(atraso.toInt(), tipo))
    }
}
