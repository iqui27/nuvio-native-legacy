package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultHttpDataSource
import org.junit.Assert.*
import org.junit.Test
import java.io.Closeable
import java.io.IOException
import java.io.InterruptedIOException
import java.net.InetAddress
import java.net.ServerSocket
import java.net.Socket
import java.net.URL
import java.util.concurrent.CopyOnWriteArrayList
import java.util.concurrent.CountDownLatch
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit

// Porta efêmera apenas em loopback. Nenhuma mídia, credencial ou origem externa.
class PromocaoTest {
    private class Ensaio(
        val tamanho: Long = 65_536L,
        val redirecionar: Boolean = false,
        val semRange: Boolean = false,
        val segurar: Boolean = false,
        val progresso: Boolean = true,
        val deslocado: Boolean = false,
        val truncado: Boolean = false,
        val eco: Boolean = false,
        val ignorarRange: Boolean = false,
        val outroHost: Boolean = false,
        val aviso: Boolean = false,
        val codificado: Boolean = false,
        val invalido: Boolean = false,
        val diminuir: Boolean = false,
        val primeiroFim: Long? = null,
        val cache: Boolean = false,
    ) : Closeable {
        private val servidor = ServerSocket(0, 8, InetAddress.getByName("127.0.0.1"))
        private val http = DefaultHttpDataSource.Factory().setConnectTimeoutMs(1500).setReadTimeoutMs(3000)
        private val preparo = HttpPreparo(http, MediaHttpBudget::tryAcquirePreload) { fail("sem vaga") }
        val carga = CargaPlayer()
        private val origem = OrigemPlayer(if (cache) DataSource.Factory { preparo.createDataSource() } else preparo,
            carga, progresso)
        val leitor = origem.createDataSource()
        val faixas = CopyOnWriteArrayList<String>()
        val consultas = CopyOnWriteArrayList<String>()
        private val chegou = CountDownLatch(1)
        private val resposta = CountDownLatch(if (segurar) 1 else 0)
        private val tarefa = Executors.newSingleThreadExecutor()
        private val serverThread = Thread {
            while (!servidor.isClosed) {
                try { servidor.accept().use { servir(it) } }
                catch (e: IOException) { /* O leitor pode cancelar a resposta em progresso. */ }
            }
        }.apply { isDaemon = true; start() }

        private fun servir(socket: Socket) {
            socket.soTimeout = 2500
            val entrada = socket.getInputStream().bufferedReader()
            val cab = generateSequence { entrada.readLine() }.takeWhile { it.isNotEmpty() }.toList()
            val caminho = cab.first().split(" ")[1]
            consultas.add(caminho)
            val saida = socket.getOutputStream()
            if (caminho == "/inicio") {
                val alvo = if (outroHost) "http://localhost:${servidor.localPort}/video" else "/video"
                saida.write("HTTP/1.1 302 Found\r\nLocation: $alvo\r\nContent-Length: 0\r\nConnection: close\r\n\r\n".toByteArray())
                return
            }
            val faixa = cab.firstOrNull { it.startsWith("Range:", true) }?.substringAfter("bytes=")
            faixas.add(faixa ?: "inteiro")
            chegou.countDown()
            check(resposta.await(4, TimeUnit.SECONDS))
            val parcial = faixa != null && !semRange && !ignorarRange
            val desvio = if (deslocado && faixas.size == 1) 1L else 0L
            val ini = if (parcial) faixa!!.substringBefore('-').toLong() + desvio else 0L
            val solicitado = if (parcial) faixa!!.substringAfter('-').toLongOrNull()?.plus(desvio) else null
            val fim = if (primeiroFim != null && faixas.size == 1) primeiroFim
                else if (eco && solicitado != null) solicitado else minOf(tamanho - 1, solicitado ?: tamanho - 1)
            if (fim < ini) {
                saida.write("HTTP/1.1 416 Range Not Satisfiable\r\nContent-Range: bytes */$tamanho\r\nContent-Length: 0\r\nConnection: close\r\n\r\n".toByteArray())
                return
            }
            val informado = if (diminuir && faixas.size > 1) tamanho - 1 else tamanho
            val ate = if (invalido && faixas.size == 1) fim + 1 else fim
            val codigo = if (parcial) "206 Partial Content\r\nContent-Range: bytes $ini-$ate/$informado" else "200 OK"
            val n = fim - ini + 1
            val range = if (semRange) "none" else "bytes"
            val tipo = if (aviso && faixas.size == 1) "text/html" else "video/mp4"
            val extra = if (codificado && faixas.size == 1) "Content-Encoding: br\r\n" else ""
            saida.write("HTTP/1.1 $codigo\r\nContent-Type: $tipo\r\nContent-Length: $n\r\nAccept-Ranges: $range\r\n${extra}Connection: close\r\n\r\n".toByteArray())
            val bloco = ByteArray(16384)
            var p = ini
            val ultimo = if (truncado) fim - 1 else fim
            while (p <= ultimo) {
                val conta = minOf(bloco.size.toLong(), ultimo - p + 1).toInt()
                for (i in 0 until conta) bloco[i] = ((p + i) % 251).toByte()
                saida.write(bloco, 0, conta)
                p += conta
            }
        }

        fun pedido(pos: Long = 0, comprimento: Long = -1L): DataSpec {
            val caminho = if (redirecionar) "inicio" else "video"
            return DataSpec.Builder().setUri(Uri.parse("http://127.0.0.1:${servidor.localPort}/$caminho"))
                .setPosition(pos).setLength(comprimento).build()
        }
        fun abrirDurantePromocao(s: DataSpec, primeiros: Int = 0) {
            val aberto = tarefa.submit<Long> {
                leitor.open(s).also { if (primeiros > 0) ler(s.position, primeiros) }
            }
            assertTrue("GET ausente", chegou.await(4, TimeUnit.SECONDS))
            assertEquals(1, MediaHttpBudget.active())
            promover()
            resposta.countDown()
            assertEquals(if (s.length >= 0L) s.length else tamanho - s.position, aberto.get(5, TimeUnit.SECONDS))
        }
        fun promover(pronto: Boolean = false, bufferMs: Long = 0L, episodio: Boolean = false,
                     pausado: Boolean = false, limitado: Boolean = false) {
            assertTrue(preparo.adotar())
            publicar(origem, pronto, bufferMs, episodio, pausado, limitado)
            origem.fabrica = ParaleloDataSource.Factory(null, emptyMap(), http)
        }
        fun ler(pos: Long, n: Int) {
            val dados = ByteArray(n)
            var lidos = 0
            while (lidos < n) {
                val q = leitor.read(dados, lidos, n - lidos)
                assertTrue(q > 0)
                lidos += q
            }
            assertArrayEquals(ByteArray(n) { ((pos + it) % 251).toByte() }, dados)
        }
        fun eof() = assertEquals(C.RESULT_END_OF_INPUT, leitor.read(ByteArray(1), 0, 1))
        override fun close() {
            resposta.countDown()
            try { leitor.close() } finally {
                servidor.close()
                tarefa.shutdownNow()
                tarefa.awaitTermination(5, TimeUnit.SECONDS)
                serverThread.join(5000)
            }
            assertEquals(0, MediaHttpBudget.active())
            assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
            assertTrue(MediaHttpBudget.peak() <= MediaHttpBudget.LIMIT)
        }
    }

    @Test fun pedidoAbertoComOkEntreGetECabecalho() {
        Ensaio(segurar = true).use {
            it.abrirDurantePromocao(it.pedido(), primeiros = 8)
            assertEquals(listOf("inteiro"), it.faixas)
        }
    }

    @Test fun resposta200CabeNoPedidoMesmoDivididaEmBlocos() {
        Ensaio(segurar = true).use {
            it.abrirDurantePromocao(it.pedido(), primeiros = 65_536)
            it.eof()
            assertEquals(listOf("inteiro"), it.faixas)
        }
    }

    @Test fun primeiroGet206EmCursoViaRedirect() {
        Ensaio(segurar = true, redirecionar = true).use {
            it.abrirDurantePromocao(it.pedido(0, 64))
            it.ler(0, 64)
            it.eof()
            assertEquals(listOf("/inicio", "/video"), it.consultas)
            assertEquals(listOf("0-63"), it.faixas)
        }
    }

    @Test fun aposCabecalhoAntesDoCorpo() {
        Ensaio().use {
            it.leitor.open(it.pedido(0, 64))
            it.promover()
            it.ler(0, 64)
            it.eof()
            assertEquals(listOf("0-63"), it.faixas)
        }
    }

    @Test fun semRangeMantemDeteccaoNormal() {
        Ensaio(semRange = true).use {
            it.leitor.open(it.pedido())
            it.promover()
            it.ler(0, 65_536)
            it.eof()
            assertEquals(listOf("inteiro", "0-1048575"), it.faixas)
        }
    }

    @Test fun pedidoDeIndice4kAcimaDe4GiB() {
        val total = 5_490_455_272L
        val ini = total - 2497
        Ensaio(tamanho = total, segurar = true).use {
            it.abrirDurantePromocao(it.pedido(ini))
            it.ler(ini, 2497)
            it.eof()
            assertEquals(listOf("$ini-"), it.faixas)
        }
    }

    @Test fun bytesJaEntreguesRetomamNoPrimeiroNaoLido() {
        Ensaio().use {
            it.leitor.open(it.pedido(0, 64))
            it.ler(0, 11)
            it.promover()
            it.ler(11, 53)
            it.eof()
            assertEquals(listOf("0-63", "11-63"), it.faixas)
        }
    }

    @Test fun cancelarAntesDaPrimeiraLeituraNaoReabre() {
        Ensaio().use {
            it.leitor.open(it.pedido(0, 64))
            it.promover()
            it.carga.cancelada = true
            assertThrows(InterruptedIOException::class.java) { it.ler(0, 64) }
            assertEquals(listOf("0-63"), it.faixas)
        }
    }

    @Test fun continuarAposCabecalhoExatamenteNoProximoByte() {
        Ensaio(segurar = true).use {
            it.abrirDurantePromocao(it.pedido())
            it.ler(0, 8)
            assertEquals(listOf("inteiro"), it.faixas)
            it.ler(8, 65_528)
            it.eof()
            assertEquals(listOf("inteiro", "8-65535"), it.faixas)
        }
    }

    @Test fun novaAberturaEmSeekNaoReutilizaRespostaRetida() {
        Ensaio().use {
            it.leitor.open(it.pedido(0, 64))
            it.promover()
            it.ler(0, 64)
            it.leitor.close()
            assertEquals(0, MediaHttpBudget.active())
            it.leitor.open(it.pedido(42, 41))
            it.ler(42, 41)
            it.eof()
            assertEquals(listOf("0-63", "42-82"), it.faixas)
        }
    }

    @Test fun zeroBytesNaoReabreNemConsomeAPrimeiraLeitura() {
        Ensaio().use {
            it.leitor.open(it.pedido())
            it.promover()
            assertEquals(0, it.leitor.read(ByteArray(0), 0, 0))
            assertEquals(listOf("inteiro"), it.faixas)
            it.ler(0, 8)
            assertEquals(listOf("inteiro"), it.faixas)
        }
    }

    @Test fun cancelamentoEntreLeiturasNaoAbreOutroGet() {
        Ensaio().use {
            it.leitor.open(it.pedido())
            it.promover()
            it.ler(0, 8)
            it.carga.cancelada = true
            assertThrows(InterruptedIOException::class.java) { it.ler(8, 12) }
            assertEquals(listOf("inteiro"), it.faixas)
        }
    }

    @Test fun bytesFaltantesNaoSaoAceitosComoEof() {
        Ensaio(truncado = true).use {
            it.leitor.open(it.pedido(0, 64))
            it.promover()
            assertThrows(IOException::class.java) { it.ler(0, 64) }
            assertEquals(listOf("0-63"), it.faixas)
        }
    }

    @Test fun respostaComOffsetErradoMantemReaberturaNormal() {
        Ensaio(deslocado = true).use {
            it.leitor.open(it.pedido(15, 64))
            it.promover()
            it.ler(15, 64)
            it.eof()
            assertEquals(listOf("15-78", "15-78"), it.faixas)
        }
    }

    @Test fun resposta200IgnorandoRangeMantemPuloNormal() {
        Ensaio(ignorarRange = true).use {
            it.leitor.open(it.pedido(15, 64))
            it.promover()
            it.ler(15, 64)
            it.eof()
            assertEquals(listOf("15-78", "15-78"), it.faixas)
        }
    }

    @Test fun promocaoAposUltimoByteDoInitConservaLeitorAteEof() {
        Ensaio(progresso = false, tamanho = 828L).use {
            val s = it.pedido()
            it.leitor.open(s.buildUpon().setUri(s.uri.toString() + ".mp4").build())
            it.ler(0, 828)
            it.promover()
            it.eof()
            it.eof()
            assertEquals(listOf("inteiro"), it.faixas)
        }
    }

    @Test fun resposta206ParcialNaoEncerraInitDeComprimentoAberto() {
        Ensaio(progresso = false, tamanho = 828L, primeiroFim = 413L).use {
            val s = it.pedido(1L)
            it.leitor.open(s.buildUpon().setUri(s.uri.toString() + ".mp4").build())
            it.ler(1, 413)
            it.promover()
            it.ler(414, 414)
            it.eof()
            assertEquals(2, it.faixas.size)
            assertTrue(it.faixas.last().startsWith("414-"))
        }
    }

    @Test fun tipoNaoProgressivoMantemCaminhoNormal() {
        Ensaio(progresso = false).use {
            it.leitor.open(it.pedido(0, 64))
            it.promover()
            it.ler(0, 64)
            assertEquals(listOf("0-63", "0-63"), it.faixas)
        }
    }

    @Test fun redeTrocadaNaoReutilizaResposta() {
        Ensaio().use {
            it.leitor.open(it.pedido(0, 64))
            it.promover()
            it.carga.redeDoPreparo++
            it.ler(0, 64)
            assertEquals(listOf("0-63", "0-63"), it.faixas)
        }
    }

    @Test fun continuarDepoisIrAoIndice4kLimitaOGetAoEofMesmoNoServidorQueEcoa() {
        val total = 5_490_455_272L
        val ini = total - 2497
        Ensaio(tamanho = total, eco = true).use {
            it.leitor.open(it.pedido())
            it.promover()
            it.ler(0, 8)
            it.ler(8, 512)
            it.leitor.close()
            it.leitor.open(it.pedido(ini))
            it.ler(ini, 2497)
            it.eof()
            assertEquals(listOf("inteiro", "8-1048583", "$ini-${total - 1}"), it.faixas)
        }
    }

    @Test fun pularParaIndice4kImediatamenteAposPrimeiraLeitura() {
        val total = 5_490_455_272L
        val ini = total - 2497
        Ensaio(tamanho = total, eco = true).use {
            it.leitor.open(it.pedido())
            it.promover()
            it.ler(0, 8)
            it.leitor.close()
            it.leitor.open(it.pedido(ini))
            it.ler(ini, 2497)
            it.eof()
            assertEquals("$ini-${total - 1}", it.faixas.last())
        }
    }

    @Test fun tetoSaturadoNaoExigeVagaExtraNaTroca() {
        Ensaio().use { e ->
            val s = e.pedido()
            e.leitor.open(s)
            val vagas = List(MediaHttpBudget.LIMIT - 1) { MediaHttpBudget.open(URL(s.uri.toString()), "player") }
            try {
                e.promover()
                assertEquals(0, MediaHttpBudget.available())
                e.ler(0, 8)
                assertEquals(0, MediaHttpBudget.available())
                e.ler(8, 13)
                assertEquals(listOf("inteiro", "8-65535"), e.faixas)
            } finally { vagas.forEach(MediaHttpBudget::close) }
        }
    }

    @Test fun trocaDeRedeAntesDaNovaAberturaDescartaOTamanho() {
        val rede = redeLivre
        try {
            Ensaio().use {
                it.leitor.open(it.pedido())
                it.promover()
                it.ler(0, 8)
                it.leitor.close()
                redeLivre++
                it.leitor.open(it.pedido(15))
                it.ler(15, 8)
                assertEquals("15-1048590", it.faixas.last())
            }
        } finally { redeLivre = rede }
    }

    @Test fun outraUrlNaoHerdaOTamanho() {
        Ensaio().use {
            val s = it.pedido(15)
            it.leitor.open(it.pedido())
            it.promover()
            it.ler(0, 8)
            it.leitor.close()
            it.leitor.open(s.buildUpon().setUri(Uri.parse(s.uri.toString() + "/outra")).build())
            it.ler(15, 8)
            assertEquals("15-1048590", it.faixas.last())
        }
    }

    @Test fun trocaDeHostMantemReaberturaSemReutilizarCabecalhosDaResposta() {
        Ensaio(redirecionar = true, outroHost = true).use {
            it.leitor.open(it.pedido(0, 64))
            it.promover()
            it.ler(0, 64)
            it.eof()
            assertEquals(listOf("0-63", "0-63"), it.faixas)
        }
    }

    @Test fun respostaInvalidaOuAvisoNaoFornecemOTamanho() {
        for (criar in listOf({ Ensaio(aviso = true) }, { Ensaio(codificado = true) })) {
            criar().use {
                it.leitor.open(it.pedido())
                it.promover()
                it.ler(0, 8)
                assertEquals(listOf("inteiro", "0-1048575"), it.faixas)
            }
        }
        Ensaio(invalido = true).use {
            it.leitor.open(it.pedido(0, 64))
            it.promover()
            it.ler(0, 64)
            assertEquals(listOf("0-63", "0-63"), it.faixas)
        }
    }

    @Test fun trocaDeTotalEntreRespostaEContinuacaoFalha() {
        Ensaio(diminuir = true, tamanho = 2_000_000L).use {
            it.leitor.open(it.pedido())
            it.promover()
            it.ler(0, 8)
            assertThrows(IOException::class.java) { it.ler(8, 8) }
        }
    }

    @Test fun semAdocaoNaoAbreNovasConexoes() {
        Ensaio().use {
            it.leitor.open(it.pedido())
            it.ler(0, 8)
            it.ler(8, 120)
            assertEquals(listOf("inteiro"), it.faixas)
            assertEquals(1, MediaHttpBudget.active())
        }
    }

    @Test fun preparoProntoCacheOuDadosDoChamadorMantemCaminhoNormal() {
        for (caso in listOf("pronto", "cache", "dados", "cabecalho")) {
            Ensaio(cache = caso == "cache").use {
                val pedido = it.pedido(0, 64).buildUpon()
                if (caso == "dados") pedido.setCustomData(Any())
                if (caso == "cabecalho") pedido.setHttpRequestHeaders(mapOf("X-Controle" to "teste"))
                it.leitor.open(pedido.build())
                it.promover(pronto = caso == "pronto")
                it.ler(0, 64)
                assertEquals(listOf("0-63", "0-63"), it.faixas)
            }
        }
    }

    @Test fun somenteFichaAtivaAindaSemReservaPodeUsarAPrimeiraLeitura() {
        for (caso in listOf("pausado", "episodio", "limitado", "reserva", "retomada", "ready")) {
            Ensaio().use {
                it.leitor.open(it.pedido(0, 64))
                it.promover(pronto = caso == "ready",
                    bufferMs = when (caso) { "reserva" -> 1; "retomada" -> -1; else -> 0 },
                    episodio = caso == "episodio", pausado = caso == "pausado", limitado = caso == "limitado")
                it.ler(0, 64)
                assertEquals(caso, listOf("0-63", "0-63"), it.faixas)
            }
        }
    }
}
