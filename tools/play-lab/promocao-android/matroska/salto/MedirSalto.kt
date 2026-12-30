package space.nuvio.nativelegacy

import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultHttpDataSource
import androidx.media3.datasource.TransferListener
import java.io.IOException
import java.security.MessageDigest
import java.util.HexFormat
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicReference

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

private fun medir(atraso: Int, perfil: String, manter: Boolean): String {
    val servidor = ServidorSalto(atraso * 1_000_000L, perfil)
    val http = DefaultHttpDataSource.Factory().setConnectTimeoutMs(3000).setReadTimeoutMs(5000)
    val rede = ParaleloDataSource.Factory(null, emptyMap(), http)
    // Abertura fria, sem HttpPreparo, cache, usuário ou segunda fábrica de mídia.
    val origem = OrigemPlayer(rede, CargaPlayer(), true)
    val eventos = Eventos()
    val fabrica = DataSource.Factory { origem.createDataSource().also { it.addTransferListener(eventos) } }
    val aberta = CountDownLatch(1)
    val falha = AtomicReference<Throwable?>()
    val controle = object : ExtracaoSalto.Controle {
        override fun indiceAberto() {
            if (perfil == "cancelar") {
                aberta.countDown()
                // Interrupção real e determinística entre open e a leitura de Cues.
                check(CountDownLatch(1).await(5, TimeUnit.SECONDS))
            }
        }
        override fun encerrada() {
            conferirOrcamento()
            check(eventos.abertos == eventos.encerrados)
            if (perfil == "normal") servidor.drenar()
        }
    }
    val extracao = ExtracaoSalto(fabrica, servidor.uri, Midia.total, manter, controle, MediaHttpBudget::active)
    val tarefa = Thread {
        try { extracao.executar(perfil == "normal", Midia.clusters) }
        catch (e: Throwable) { falha.set(e) }
    }
    servidor.use {
        tarefa.start()
        if (perfil == "cancelar") {
            check(aberta.await(6, TimeUnit.SECONDS))
            tarefa.interrupt()
        }
        tarefa.join(25_000)
        if (tarefa.isAlive) {
            tarefa.interrupt()
            tarefa.join(5000)
            error("Tempo do ensaio excedido")
        }
    }
    conferirOrcamento()
    check(eventos.abertos == eventos.encerrados)
    check(eventos.bytes == extracao.fases.sumOf { it.bytes })
    val erro = falha.get()
    val estado = when {
        erro == null -> "ok"
        perfil == "cancelar" && erro is InterruptedException -> "cancelado"
        perfil == "invalido" && erro is IOException -> "faixa_invalida"
        perfil == "truncado" && erro is IOException -> "leitura_curta"
        else -> throw erro
    }
    val pedidos = servidor.pedidos.sortedBy { it.instante }
    val linhas = mutableListOf<String>()
    for ((i, fase) in extracao.fases.withIndex()) {
        val proxima = extracao.fases.getOrNull(i + 1)?.inicio ?: Long.MAX_VALUE
        val lote = pedidos.filter { it.instante >= fase.inicio && it.instante < proxima }
        val pontos = if (estado == "ok") fase.amostras.filter { it.ordem in listOf(1, 8, 24) } else listOf(null)
        for (a in pontos) {
            val fim = a?.instante ?: Long.MAX_VALUE
            val antes = lote.filter { it.instante <= fim }
            val indice = lote.firstOrNull { it.inicio == Midia.cues }
            check(antes.isNotEmpty())
            val sha = a?.let { HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(it.conteudo)) }
            linhas.add(listOf(
                fase.alvo, a?.ordem ?: 0, estado, Midia.total, Midia.cues, fase.posicao, fase.mapaUs,
                fase.cursor, if (fase.guardou) 1 else 0, if (fase.reutilizou) 1 else 0,
                fase.saltos.joinToString("_").ifEmpty { "-" }, indice?.ativos ?: -1, fase.noIndice,
                fase.primeira - fase.inicio, a?.let { it.instante - fase.inicio } ?: -1L,
                a?.bytes ?: fase.bytes, a?.pts ?: -1, a?.conteudo?.size ?: 0,
                sha ?: "-", a?.let { fase.sequencia(it.ordem) } ?: "-",
                antes.size, antes.sumOf { it.ate(fim) },
                antes.joinToString("_") { "${it.inicio}-${it.fim}" },
                lote.size, lote.sumOf { it.enviados }, lote.maxOf { it.ativos },
                MediaHttpBudget.active(), MediaHttpBudget.available(), eventos.abertos, eventos.encerrados
            ).joinToString(","))
        }
    }
    return linhas.joinToString(";")
}

fun main() {
    check(Midia.total > 0 && MediaHttpBudget.LIMIT == 4)
    while (true) {
        val (atraso, perfil, lado) = (readLine() ?: return).split(' ')
        println(medir(atraso.toInt(), perfil, lado == "S"))
    }
}
