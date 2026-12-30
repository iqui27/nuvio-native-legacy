package space.nuvio.nativelegacy

import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultHttpDataSource
import androidx.media3.datasource.TransferListener
import java.io.InterruptedIOException
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicReference

internal class Espera(val posicao: Long, val inicio: Long, val pronta: Boolean) {
    var fim = 0L
}

internal object Observador {
    var bloco = false
    var inicioSonda = -1L
    @Volatile var fimSonda = -1L
    var dividir = false
    val esperas = ArrayList<Espera>()
    var contatoInicial = CountDownLatch(1)

    fun reiniciar(b: Boolean) {
        bloco = b
        inicioSonda = -1L
        fimSonda = -1L
        dividir = false
        esperas.clear()
        contatoInicial = CountDownLatch(1)
    }

    fun registrarSonda(inicio: Long, fim: Long, ativa: Boolean) {
        // A volta de Cues substitui o registro da sonda descartada do cabeçalho.
        check(esperas.isEmpty())
        inicioSonda = inicio
        fimSonda = fim
        dividir = ativa
    }

    fun contato(posicao: Long, pronta: Boolean): Espera {
        val e = Espera(posicao, System.nanoTime(), pronta)
        esperas.add(e)
        contatoInicial.countDown()
        return e
    }
}

private class Eventos : TransferListener {
    var abertos = 0
    var encerrados = 0
    var bytes = 0L
    override fun onTransferInitializing(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) {
        check(dataSpec.flags == 6 && dataSpec.key == null)
        check(dataSpec.httpRequestHeaders == mapOf("Icy-MetaData" to "1"))
    }
    override fun onTransferStart(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) { abertos++ }
    override fun onTransferEnd(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) { encerrados++ }
    override fun onBytesTransferred(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean, bytesTransferred: Int) {
        bytes += bytesTransferred
    }
}

private fun conferirOrcamento() {
    val limite = System.nanoTime() + 4_000_000_000L
    while (MediaHttpBudget.active() != 0 || MediaHttpBudget.available() != MediaHttpBudget.LIMIT) {
        check(System.nanoTime() < limite)
        Thread.sleep(1)
    }
    check(MediaHttpBudget.peak() <= MediaHttpBudget.LIMIT)
}

private fun medir(taxa: Int, atraso: Int, perfil: String, b: Boolean): String {
    Observador.reiniciar(b)
    val servidor = ServidorBloco(taxa, atraso, perfil)
    val http = DefaultHttpDataSource.Factory().setConnectTimeoutMs(3000).setReadTimeoutMs(5000)
    val rede = ParaleloDataSource.Factory(null, emptyMap(), http)
    val origem = OrigemPlayer(rede, CargaPlayer(), true)
    val eventos = Eventos()
    val fonte = origem.createDataSource().also { it.addTransferListener(eventos) }
    val falha = AtomicReference<Throwable?>()
    val ex = ExtracaoBloco()
    val tarefa = Thread {
        try { ex.ler(fonte, servidor.uri, Midia.total, Midia.cues) }
        catch (e: Throwable) { falha.set(e) }
    }
    servidor.use {
        tarefa.start()
        if (perfil == "cancelar") {
            check(Observador.contatoInicial.await(15, TimeUnit.SECONDS))
            tarefa.interrupt()
        }
        tarefa.join(45_000)
        if (tarefa.isAlive) {
            tarefa.interrupt()
            tarefa.join(5000)
            error("Tempo do ensaio excedido")
        }
        conferirOrcamento()
    }
    val fim = System.nanoTime()
    conferirOrcamento()
    check(eventos.abertos == eventos.encerrados && eventos.bytes == ex.bytes)
    val erro = falha.get()
    val estado = when {
        erro == null -> "ok"
        perfil == "cancelar" && erro is InterruptedIOException -> "cancelado"
        perfil == "bloco_curto" && erro is FalhaDownloadParalelo -> "rejeitado"
        else -> throw erro
    }
    check(ex.saltos == listOf(Midia.cues, ex.cursor))
    check(Observador.inicioSonda == ex.cursor)
    val pedidos = servidor.pedidos.sortedBy { it.instante }
    val retorno = pedidos.filter { it.inicio != 0L && it.inicio != Midia.cues }
    check(retorno.first().inicio == ex.cursor)
    val inicioRetorno = retorno.first().inicioCorpo
    val lista = pedidos.joinToString("_") {
        val ultimo = it.escritas.lastOrNull()?.first ?: ex.inicio
        listOf(it.inicio, it.fim, it.servidoAte, it.instante - ex.inicio, ultimo - ex.inicio, it.enviados)
            .joinToString("-")
    }
    val esperas = Observador.esperas.joinToString("_") {
        check(it.fim >= it.inicio)
        listOf(it.posicao, it.inicio - ex.inicio, it.fim - it.inicio, if (it.pronta) 1 else 0)
            .joinToString("-")
    }
    check(esperas.isNotEmpty() && ex.marcos.isNotEmpty())
    val ultimoPacote = pedidos.maxOf { it.escritas.lastOrNull()?.first ?: ex.inicio }
    val link = servidor.link
    return ex.marcos.joinToString(";") { m ->
        val antes = pedidos.filter { it.instante <= m.instante }
        val escritos = antes.sumOf { it.ate(m.instante) }
        val naVolta = retorno.sumOf { it.ate(m.instante) }
        check(escritos * 1_000_000_000L <= (m.instante - link.inicio) * link.bytesPorSegundo)
        check(naVolta * 1_000_000_000L <= (m.instante - inicioRetorno) * link.bytesPorSegundo)
        listOf(
            estado, m.alvo, m.instante - ex.inicio, ex.primeira - ex.inicio,
            m.videos, m.audios, m.videoUs, m.audioUs, m.ptsVideo, m.bytes, ex.primeiraVideo(), ex.sequencia(m),
            Midia.total, Midia.cues, ex.cursor, Observador.inicioSonda, Observador.fimSonda,
            if (Observador.dividir) 1 else 0,
            antes.size, escritos, pedidos.size, pedidos.sumOf { it.enviados }, link.reservados,
            link.inicio - ex.inicio, link.fim - ex.inicio, inicioRetorno - ex.inicio, naVolta,
            Observador.esperas.count { it.inicio <= m.instante }, esperas, lista,
            ex.termino - ex.inicio, ex.fechado - ex.inicio, ultimoPacote - ex.inicio, fim - ex.inicio,
            pedidos.maxOf { it.ativos }, MediaHttpBudget.active(), MediaHttpBudget.available(),
            eventos.abertos, eventos.encerrados, eventos.bytes
        ).joinToString(",")
    }
}

fun main() {
    check(Midia.total > 0 && MediaHttpBudget.LIMIT == 4)
    while (true) {
        val (taxa, atraso, perfil, lado) = (readLine() ?: return).split(' ')
        println(medir(taxa.toInt(), atraso.toInt(), perfil, lado == "B"))
    }
}
