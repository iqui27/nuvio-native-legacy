package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.datasource.*
import org.junit.Assert.*
import org.junit.Test
import java.io.Closeable
import java.io.EOFException
import java.io.IOException
import java.io.InterruptedIOException

// Contrato do DataSpec de ProgressiveMediaPeriod. A origem serial controlada
// fixa a fragmentação de cada retorno. A retomada usa HTTP real em loopback.
class IntegradoTest {
    private class Caso(
        val bloco: Int = 4096,
        extra: Map<String, List<String>> = emptyMap(),
        val perfil: String = "normal",
        val antesDoPlay: Int = 0,
        val adiar: Boolean = false,
        val ficha: Boolean = true,
        val alterarUrl: Boolean = false,
        val total: Long = 5_490_455_272L,
        pedido: (DataSpec) -> DataSpec = { it }
    ) : Closeable {
        val servidor = Servidor(0L, 0, perfil)
        val carga = CargaPlayer()
        val spec = pedido(Extracao.progressivo(servidor.uri, 0L))
        private val disponivel = total - spec.position
        val http = DefaultHttpDataSource.Factory().setConnectTimeoutMs(1500).setReadTimeoutMs(2000)
        val rede = redeLivre
        var leituras = 0
        var pedidoSerial = 0
        var durante: () -> Unit = {}
        private val preparo = HttpPreparo(DataSource.Factory {
            object : HttpDataSource by http.createDataSource() {
                override fun open(dataSpec: DataSpec) = disponivel
                override fun getUri() = if (alterarUrl) android.net.Uri.parse(spec.uri.toString() + "?outra") else spec.uri
                override fun getResponseCode() = if (spec.position == 0L) 200 else 206
                override fun getResponseHeaders() = mapOf(
                    "Content-Type" to listOf("video/x-matroska"),
                    "Content-Length" to listOf(disponivel.toString()),
                    "Accept-Ranges" to listOf("bytes")
                ) + (if (spec.position == 0L) emptyMap() else mapOf(
                    "Content-Range" to listOf("bytes ${spec.position}-${total - 1}/$total"))) + extra
                override fun read(buffer: ByteArray, offset: Int, length: Int): Int {
                    check(++leituras == 1)
                    pedidoSerial = length
                    if (bloco == 0) return C.RESULT_END_OF_INPUT
                    val n = minOf(bloco, length)
                    Midia.pacote(spec.position, n).copyInto(buffer, offset)
                    if (perfil == "invalido") buffer[offset] = 0
                    durante()
                    return n
                }
                override fun close() = Unit
            }
        }, MediaHttpBudget::tryAcquirePreload) { error("sem vaga") }
        val origem = OrigemPlayer(preparo, carga, true)
        val leitor = origem.createDataSource()
        val inicios get() = servidor.pedidos.map { it.inicio }
        init {
            origem.fichaDoInicio = ficha
            leitor.open(spec)
            if (antesDoPlay > 0) assertEquals(antesDoPlay, ler(0, antesDoPlay))
            if (!adiar) adotar()
        }
        fun adotar(pausada: Boolean = false) {
            check(preparo.adotar())
            publicar(origem, false, 0L, false, pausada, false)
            promover()
        }
        fun promover() { origem.fabrica = ParaleloDataSource.Factory(null, emptyMap(), http) }
        fun ler(de: Int, tamanho: Int): Int {
            val b = ByteArray(tamanho + 6) { 17 }
            val n = leitor.read(b, 3, tamanho)
            assertTrue(n in 1..tamanho)
            val esperado = Midia.pacote(spec.position + de, n)
            if (perfil == "invalido" && de == 0) esperado[0] = 0
            assertArrayEquals(esperado, b.copyOfRange(3, 3 + n))
            assertTrue(b.take(3).all { it == 17.toByte() } && b.drop(3 + n).all { it == 17.toByte() })
            return n
        }
        override fun close() {
            redeLivre = rede
            try { leitor.close() } finally { servidor.close() }
            assertEquals(0, servidor.erros.get())
            assertEquals(0, MediaHttpBudget.active())
            assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
        }
    }

    @Test fun somentePedidoProgressivoDaVersaoEmbarcada() {
        Caso().use {
            val s = it.spec
            assertEquals(6, s.flags)
            assertEquals(mapOf("Icy-MetaData" to "1"), s.httpRequestHeaders)
            fun aceita(p: DataSpec, total: Long = 5_490_455_272L, n: Int = 4) =
                HttpPreparo.pedidoMkv(p, total, n)
            assertTrue(aceita(s))
            assertTrue(aceita(s.buildUpon().setUri("https://media.example/V.MKV?x=1").build()))
            assertFalse(aceita(s.buildUpon().setUri("https://media.example/V.mp4?x=.mkv").build()))
            assertFalse(aceita(s, total = 1_048_576L))
            assertFalse(aceita(s, n = 8))
            assertFalse(aceita(s.subrange(1L)))
            assertFalse(aceita(s.buildUpon().setUriPositionOffset(1L).build()))
            assertFalse(aceita(s.buildUpon().setKey("cache").build()))
            assertFalse(aceita(s.buildUpon().setLength(1024L).build()))
            assertFalse(aceita(s.buildUpon().setCustomData(Any()).build()))
            assertFalse(aceita(s.buildUpon().setHttpMethod(DataSpec.HTTP_METHOD_HEAD).build()))
            assertFalse(aceita(s.buildUpon().setHttpBody(byteArrayOf(1)).build()))
            for (f in listOf(0, 1, 2, 4, 7, 8)) assertFalse(aceita(s.buildUpon().setFlags(f).build()))
        }
    }

    @Test fun todosOsRetornosCurtosConservamCadaByte() {
        for (tam in listOf(1, 2, 3, 4, 5, 256, 759, 760, 761, 4095, 4096, 8000)) {
            Caso(tam, adiar = true).use { c ->
                val n = minOf(tam, 4096)
                val primeiro = c.ler(0, 4)
                c.adotar()
                assertEquals(minOf(n, 4), primeiro)
                if (n > 4) assertEquals(n - 4, c.ler(4, n + 6))
                assertEquals(1, c.leituras)
                assertTrue(c.inicios.isEmpty())
                c.ler(n, 64)
                assertEquals(listOf(n.toLong()), c.inicios)
            }
        }
    }

    @Test fun cabecalhosExtrasOuPedidoNaoPadraoReabremNaOrigem() {
        for (extra in listOf(mapOf("Icy-MetaData" to "0"), mapOf("Icy-MetaData" to " 1"),
                mapOf("Icy-MetaData" to "1", "X-Sonda" to "a"), mapOf("X-Sonda" to "1"))) {
            Caso(pedido = { it.buildUpon().setHttpRequestHeaders(extra).build() }).use {
                it.ler(0, 4)
                assertEquals(0, it.leituras)
                assertEquals(listOf(0L), it.inicios)
            }
        }
    }

    @Test fun respostaIcyOuVariavelNaoSeMisturaComRespostaDeArquivo() {
        for ((k, v) in listOf("IcY-meTaint" to "8192", "icy-name" to "teste", "Vary" to "*",
                "vARY" to "Accept-Encoding, icY-MetaData", "Content-Encoding" to "gzip")) {
            Caso(extra = mapOf(k to listOf(v))).use {
                it.ler(0, 4)
                assertEquals(0, it.leituras)
                assertEquals(listOf(0L), it.inicios)
            }
        }
        Caso(adiar = true, extra = mapOf("Vary" to listOf("Accept-Encoding"))).use {
            it.ler(0, 4)
            assertEquals(1, it.leituras)
            it.adotar()
            it.ler(4, 20)
            assertTrue(it.inicios.isEmpty())
        }
    }

    @Test fun cancelamentoDentroDaLeituraNaoEntregaBytes() {
        Caso(adiar = true).use { c ->
            val b = ByteArray(4)
            c.durante = { c.carga.cancelada = true }
            assertThrows(InterruptedIOException::class.java) { c.leitor.read(b, 0, 4) }
            assertArrayEquals(ByteArray(4), b)
            assertTrue(c.inicios.isEmpty())
        }
    }

    @Test fun adotarDuranteALeituraSoAproveitaSobraNaMesmaRede() {
        for (trocarRede in listOf(true, false)) {
            Caso(adiar = true).use { c ->
                c.durante = {
                    c.adotar()
                    if (trocarRede) redeLivre++
                }
                c.ler(0, 4)
                c.ler(4, 17)
                assertEquals(1, c.leituras)
                assertEquals(if (trocarRede) listOf(0L) else emptyList<Long>(), c.inicios)
            }
        }
    }

    @Test fun eofAntesDoCabecalhoNaoViraVideo() {
        Caso(0, adiar = true).use { c ->
            assertThrows(EOFException::class.java) { c.leitor.read(ByteArray(4), 0, 4) }
            assertTrue(c.inicios.isEmpty())
        }
    }

    @Test fun seOPlayJaChegouNaoEsperaPeloCorpoSerial() {
        Caso().use { c ->
            c.durante = { fail("leitura serial depois do clique") }
            c.ler(0, 4)
            assertEquals(0, c.leituras)
            assertEquals(listOf(0L), c.inicios)
        }
    }

    @Test fun semEbmlNaoPulaBytesNaOrigemNemOsLevaParaOutraFabrica() {
        Caso(adiar = true, perfil = "invalido").use { c ->
            c.ler(0, 4)
            c.ler(4, 8)
            assertEquals(4096, c.pedidoSerial)
            assertTrue(c.inicios.isEmpty())
            c.adotar()
            c.ler(12, 8)
            assertEquals(listOf(12L), c.inicios)
        }
    }

    @Test fun aFichaSemPromocaoEntregaTodaASobraUmaVez() {
        Caso(adiar = true).use { c ->
            c.ler(0, 4)
            c.ler(4, 1)
            assertEquals(4091, c.ler(5, 6000))
            assertEquals(1, c.leituras)
            assertTrue(c.inicios.isEmpty())
        }
    }

    @Test fun pedidoForaDaFichaOuPausadoContinuaNoByteLogico() {
        for (ficha in listOf(true, false)) {
            Caso(adiar = true, ficha = ficha).use { c ->
                c.ler(0, 4)
                assertEquals(if (ficha) 4096 else 4, c.pedidoSerial)
                c.adotar(pausada = ficha)
                c.ler(4, 8)
                assertEquals(listOf(4L), c.inicios)
            }
        }
    }

    @Test fun respostaIcyOuVaryDoPreparoNaoAutorizaALeituraMaior() {
        for (campo in listOf("icy-metaint" to "128", "Vary" to "Icy-MetaData")) {
            Caso(adiar = true, extra = mapOf(campo.first to listOf(campo.second))).use { c ->
                c.ler(0, 4)
                assertEquals(4, c.pedidoSerial)
                c.adotar()
                c.ler(4, 8)
                assertEquals(listOf(4L), c.inicios)
            }
        }
    }

    private val posIndice = 5_490_452_775L

    @Test fun limiteExatoDoIndiceMesmoComParteJaEntregue() {
        for (lidos in listOf(0, 1, 2496)) {
            Caso(perfil = "eco", antesDoPlay = lidos, pedido = { it.subrange(posIndice) }).use { c ->
                c.ler(lidos, 4096)
                assertEquals(if (lidos == 0) 0 else 1, c.leituras)
                assertEquals(listOf(posIndice + lidos), c.inicios)
                assertEquals(c.total - 1, c.servidor.pedidos.single().solicitado)
            }
        }
    }

    @Test fun fimConhecidoSomenteNaJanelaDoPedido() {
        Caso().use { c ->
            val s = c.spec.subrange(posIndice)
            assertTrue(HttpPreparo.fimMkv(s, 2497))
            assertTrue(HttpPreparo.fimMkv(s, 1_048_576))
            assertFalse(HttpPreparo.fimMkv(s, 1_048_577))
            assertFalse(HttpPreparo.fimMkv(s, 0))
            assertFalse(HttpPreparo.fimMkv(s.buildUpon().setLength(2497L).build(), 2497))
            assertFalse(HttpPreparo.fimMkv(s.buildUpon().setKey("outro").build(), 2497))
            assertFalse(HttpPreparo.fimMkv(s.buildUpon().setHttpRequestHeaders(emptyMap()).build(), 2497))
            assertFalse(HttpPreparo.fimMkv(c.spec.subrange(1), 2497))
        }
    }

    @Test fun tamanhoDaCaudaNaoSobreviveATrocaOuRespostaIncoerente() {
        for (tipo in listOf("url", "rede", "icy", "fim")) {
            val extra = when (tipo) {
                "icy" -> mapOf("icy-metaint" to listOf("512"))
                "fim" -> mapOf("Content-Range" to listOf("bytes $posIndice-5490455272/5490455272"))
                else -> emptyMap()
            }
            Caso(perfil = "eco", alterarUrl = tipo == "url", extra = extra,
                pedido = { it.subrange(posIndice) }).use { c ->
                if (tipo == "rede") redeLivre++
                assertThrows(IOException::class.java) { c.ler(0, 1) }
                assertEquals(0, c.leituras)
                assertEquals(posIndice, c.inicios.first())
                assertTrue(c.servidor.pedidos.first().solicitado >= c.total)
            }
        }
    }

    @Test fun tamanhoAlteradoNoSegundoPedidoContinuaSendoRecusado() {
        Caso(total = 5_490_455_273L, pedido = { it.subrange(posIndice) }).use { c ->
            assertThrows(IOException::class.java) { c.ler(0, 1) }
            assertEquals(0, c.leituras)
        }
    }
}
