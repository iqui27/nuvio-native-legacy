package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultHttpDataSource
import java.io.IOException
import java.io.InterruptedIOException
import java.security.MessageDigest

/** Cada JVM serve somente uma mídia local, uma sessão por vez, sem credenciais. */
internal object Caso {
    const val etag = "\"fixture-v1\""
    var modo = "N"
    var tipo = "normal"
    val chaveSessao: String? get() = if (tipo == "com_chave") "sessao-ficticia" else null
    var imutavel = false
    var atestado = false
    var ampliou = false
    var usou = false
    var posicao = -1L
    val comprimentos = ArrayList<Long>()
    val conhecidos = ArrayList<Long>()
    private var tamanho = 0L
    fun total() = tamanho

    fun iniciar(lado: String, perfil: String, cauda: Boolean, n: Int) {
        Observador.reiniciar("4")
        modo = lado
        tipo = perfil
        imutavel = tipo != "mutavel"
        atestado = false
        ampliou = false
        usou = false
        comprimentos.clear()
        conhecidos.clear()
        // Somente a cauda do arquivo é lida. Cada extensão lógica reproduz
        // um teste prévio, com o fim real desta mídia como conteúdo.
        tamanho = if (tipo != "legado") Midia.total else when (n) {
            2_497 -> 5_490_455_272L
            204_800 -> 24_891_962_527L
            612_132 -> 54_212_259_960L
            else -> error("comprimento legado inesperado")
        }
        posicao = if (cauda) total() - n else 20_000_023L
    }
}

private fun spec(servidor: ServidorBloco, pos: Long, n: Long): DataSpec =
    DataSpec.Builder().setUri(servidor.uri).setPosition(pos).setLength(n).setKey(Caso.chaveSessao)
        .setFlags(DataSpec.FLAG_DONT_CACHE_IF_LENGTH_UNKNOWN or DataSpec.FLAG_ALLOW_CACHE_FRAGMENTATION)
        .setHttpRequestHeaders(mapOf("Icy-MetaData" to "1")).build()

private fun origem(): OrigemPlayer {
    val http = DefaultHttpDataSource.Factory().setConnectTimeoutMs(3000).setReadTimeoutMs(5000)
    return OrigemPlayer(ParaleloDataSource.Factory(null, emptyMap(), http), CargaPlayer(), true)
}

private fun confirmar(fabrica: OrigemPlayer, servidor: ServidorBloco) {
    val fonte = fabrica.createDataSource()
    try {
        check(fonte.open(spec(servidor, 0L, 1L)) == 1L)
        val b = ByteArray(1)
        check(fonte.read(b, 0, 1) == 1)
        Midia.conferir(0, b)
        check(fonte.read(b, 0, 1) == C.RESULT_END_OF_INPUT)
    } finally {
        fonte.close()
    }
    conferirOrcamento()
    check(Caso.atestado && Caso.conhecidos.single() < 0L && servidor.pedidos.size == 1)
}

private fun faixas(pedidos: List<Pedido>, inicio: Long) = pedidos.joinToString("_") {
    val fim = it.escritas.lastOrNull()?.first ?: inicio
    listOf(it.inicio, it.fim, it.servidoAte, it.instante - inicio,
        maxOf(0L, it.inicioCorpo - inicio), fim - inicio, it.enviados).joinToString("-")
}

private fun contabilizar(servidor: ServidorBloco, eventos: Eventos) {
    conferirOrcamento()
    check(eventos.abertos == eventos.encerrados && servidor.pedidos.isNotEmpty())
    for (p in servidor.pedidos) {
        if (p.enviados > 0L && servidor.link.individual > 0L)
            check(p.enviados * 1_000_000_000L <=
                (p.escritas.last().first - p.inicioCorpo) * servidor.link.individual)
    }
}

private fun medir(n: Int, atraso: Int, perfil: String, cauda: Boolean, tipo: String, lado: String): String {
    Caso.iniciar(lado, tipo, cauda, n)
    val pos = Caso.posicao
    val total = Caso.total()
    val solicitado = if (tipo in listOf("legado", "aberta")) C.LENGTH_UNSET.toLong() else n.toLong()
    val preparar = tipo !in listOf("legado", "desconhecido")
    check(pos > 0 && pos + n <= total && (solicitado >= 0L || cauda))
    val dados = ByteArray(n)
    val eventos = Eventos()
    val fabrica = origem()
    val servidor = ServidorBloco(8, atraso, perfil)
    var lidos = 0
    var estado = "ok"
    var erro = "nenhum"
    var preparou = 0L
    var abriu = 0L
    var leitura = 0L
    val inicio: Long
    val fim: Long
    val fechado: Long
    servidor.use {
        if (preparar) {
            val antes = System.nanoTime()
            confirmar(fabrica, servidor)
            preparou = System.nanoTime() - antes
        }
        val fonte: DataSource = fabrica.createDataSource().also { it.addTransferListener(eventos) }
        val pedido = spec(servidor, pos, solicitado)
        inicio = System.nanoTime()
        try {
            check(fonte.open(pedido) == n.toLong())
            abriu = System.nanoTime() - inicio
            if (tipo == "sem_consumo") {
                estado = "abandonado"
            } else {
                while (lidos < n) {
                    // O próximo read observa a interrupção em todos os braços no mesmo byte.
                    if (tipo == "cancelar" && lidos == 65_536) Thread.currentThread().interrupt()
                    val limite = if (tipo == "cancelar" && lidos < 65_536) 65_536 - lidos else 65_536
                    val recebido = fonte.read(dados, lidos, minOf(n - lidos, limite))
                    check(recebido > 0)
                    if (lidos == 0) leitura = System.nanoTime() - inicio
                    lidos += recebido
                }
                check(fonte.read(ByteArray(1), 0, 1) == C.RESULT_END_OF_INPUT)
            }
        } catch (e: IOException) {
            if (tipo == "cancelar") {
                check(e is InterruptedIOException && Thread.interrupted())
                estado = "cancelado"
            } else {
                check(tipo in listOf("curtas", "truncada", "tamanho", "offset", "sem_range", "versao"))
                estado = "rejeitado"
            }
            erro = e.javaClass.simpleName
        } finally {
            fim = System.nanoTime()
            fonte.close()
            fechado = System.nanoTime()
        }
        conferirOrcamento()
    }
    val encerrado = System.nanoTime()
    contabilizar(servidor, eventos)
    check(eventos.bytes == lidos.toLong())
    val parte = dados.copyOf(lidos)
    Midia.conferir((pos - total + Midia.total).toInt(), parte)
    val hash = MessageDigest.getInstance("SHA-256").digest(parte).joinToString("") { "%02x".format(it) }
    check(Caso.conhecidos.size == if (preparar) 2 else 1)
    check(Caso.comprimentos.last() == solicitado)
    val pedidos = servidor.pedidos.sortedBy { it.instante }
    val previos = pedidos.filter { it.instante < inicio }
    check(previos.size == if (preparar) 1 else 0)
    val alvo = pedidos.drop(previos.size)
    check(alvo.first().inicio == pos)
    return listOf(estado, erro, total, pos, solicitado, Caso.conhecidos.last(),
        if (Caso.ampliou) 1 else 0, if (Caso.usou) 1 else 0,
        previos.size, previos.sumOf { it.enviados }, preparou,
        abriu, leitura, fim - inicio, fechado - inicio, encerrado - inicio,
        lidos, hash, eventos.abertos, eventos.encerrados, eventos.bytes,
        alvo.count { it.instante <= fim }, alvo.sumOf { it.ate(fim) },
        alvo.size, alvo.sumOf { it.enviados }, alvo.maxOf { it.ativos },
        Observador.esperas.size, MediaHttpBudget.active(), MediaHttpBudget.available(),
        servidor.link.individual, faixas(alvo, inicio)).joinToString(",")
}

private fun extrair(lado: String): String {
    Caso.iniciar(lado, "mkv", false, 0)
    val eventos = Eventos()
    val servidor = ServidorBloco(8, 25, "normal")
    val leitor = origem().createDataSource().also { it.addTransferListener(eventos) }
    val ex = ExtracaoBloco()
    servidor.use {
        ex.ler(leitor, servidor.uri, Midia.total, Midia.cues)
        conferirOrcamento()
    }
    contabilizar(servidor, eventos)
    check(ex.saltos == listOf(Midia.cues, ex.cursor) && ex.marcos.size == 2)
    check(eventos.abertos == 3 && eventos.bytes == ex.bytes)
    check(Caso.atestado && !Caso.usou && !Caso.ampliou)
    check(Caso.comprimentos == listOf(-1L, -1L, -1L))
    check(Caso.conhecidos == listOf(-1L, Midia.total, Midia.total))
    val amostra = ex.marcos.first()
    val fim = ex.marcos.last()
    val pedidos = servidor.pedidos.sortedBy { it.instante }
    return listOf(Midia.total, Midia.cues, ex.cursor, Caso.comprimentos.joinToString("_"),
        Caso.conhecidos.joinToString("_"), if (Caso.usou) 1 else 0, if (Caso.ampliou) 1 else 0,
        amostra.instante - ex.inicio, amostra.bytes, ex.primeiraVideo(), fim.instante - ex.inicio,
        fim.videoUs, fim.audioUs, fim.bytes, ex.sequencia(fim),
        pedidos.count { it.instante <= amostra.instante }, pedidos.count { it.instante <= fim.instante },
        pedidos.size, pedidos.sumOf { it.enviados }, pedidos.maxOf { it.ativos },
        eventos.abertos, eventos.encerrados, MediaHttpBudget.available(), faixas(pedidos, ex.inicio)).joinToString(",")
}

fun main(args: Array<String>) {
    check(args.isEmpty() && Midia.total > 0 && MediaHttpBudget.LIMIT == 4)
    while (true) {
        val linha = (readLine() ?: return).split(' ')
        if (linha[0] == "mkv") println(extrair(linha[1]))
        else println(medir(linha[0].toInt(), linha[1].toInt(), linha[2], linha[3] == "cauda", linha[4], linha[5]))
    }
}
