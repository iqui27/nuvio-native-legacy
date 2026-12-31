package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.datasource.DataSourceException
import androidx.media3.datasource.DataSpec
import org.junit.Assert.*
import org.junit.Test
import java.io.ByteArrayInputStream
import java.io.IOException
import java.net.HttpURLConnection
import java.net.URL

class ParaleloCaudaTest {
    private val total = 5_490_455_272L
    private val inicio = total - 2497
    private val chave = "https://addon.invalid/video"
    private val cdn = "https://cdn.invalid/video"
    private val novo = "https://novo.invalid/video"
    private val cauda = "bytes=$inicio-${total - 1}"
    private var agora = 1000L
    private val destinos = DestinosAddon { agora }
    private val pedidos = mutableListOf<String>()
    private val caminhos = mutableListOf<String>()
    private var direto = false
    private var mesmoHost = false
    private var renovar = false
    private var tamanhoNovo = total
    private var novoSemRange = false
    private var truncar = false
    private var cabecalho: String? = null
    private var aoConsultar: (() -> Unit)? = null
    private var aoLerFaixa: (() -> Unit)? = null

    // Ao contrario de ConexaoFaixa, este CDN ecoa o fim solicitado ate quando
    // passa do EOF. O corpo sintetico so existe para a faixa realmente lida.
    private fun conectar(url: URL) = object : HttpURLConnection(url) {
        override fun connect() = Unit
        override fun disconnect() = Unit
        override fun usingProxy() = false
        private val tamanho = if (url.host == "novo.invalid" || url.host == "addon.invalid") tamanhoNovo else total
        private val faixa get() = getRequestProperty("Range").removePrefix("bytes=")
        private val ini get() = faixa.substringBefore('-').toLong()
        private val fim get() = faixa.substringAfter('-').toLong().let {
            if (tamanho == total) it else minOf(it, tamanho - 1)
        }
        private val codigo by lazy {
            pedidos.add(getRequestProperty("Range"))
            caminhos.add(url.path)
            when {
                url.host == "addon.invalid" && url.path == "/video" && !direto ->
                    if (mesmoHost) HTTP_MOVED_TEMP else 307
                url.host == "addon.invalid" -> {
                    aoConsultar?.invoke()
                    if (novoSemRange) HTTP_OK else HTTP_PARTIAL
                }
                url.host == "cdn.invalid" && renovar -> {
                    aoConsultar?.invoke()
                    HTTP_FORBIDDEN
                }
                url.host == "novo.invalid" && novoSemRange -> HTTP_OK
                else -> HTTP_PARTIAL
            }
        }
        override fun getResponseCode() = codigo
        override fun getHeaderField(name: String?): String? = when (name) {
            "Location" -> if (mesmoHost) "/midia" else if (renovar) novo else cdn
            "Content-Range" -> {
                aoLerFaixa?.invoke()
                cabecalho ?: "bytes $ini-$fim/$tamanho"
            }
            else -> null
        }
        override fun getContentLengthLong() = if (codigo == HTTP_OK) tamanho else fim - ini + 1
        override fun getInputStream(): ByteArrayInputStream {
            check(contentLengthLong in 1..2497)
            val n = contentLengthLong.toInt() - if (truncar) 1 else 0
            return ByteArrayInputStream(ByteArray(n) { ((ini + it) % 251).toByte() })
        }
    }

    private fun fonte() = ParaleloDataSource(null, emptyMap(), destinos = destinos,
        novaConexao = ::conectar, dormir = {})
    private fun pedido(pos: Long, tamanho: Long = C.LENGTH_UNSET.toLong()) =
        DataSpec.Builder().setUri(Uri.parse(chave)).setPosition(pos).setLength(tamanho).build()

    private fun guardar() {
        val fonte = fonte()
        try { assertEquals(2L, fonte.open(pedido(0, 2))) } finally { fonte.close() }
        assertEquals(total, destinos.tamanhoDe(chave))
        pedidos.clear()
        caminhos.clear()
    }

    private fun lerCauda(tamanho: Long = C.LENGTH_UNSET.toLong()) {
        val fonte = fonte()
        try {
            val len = try { fonte.open(pedido(inicio, tamanho)) }
            catch (e: IOException) { throw AssertionError("faixas pedidas: $pedidos", e) }
            assertEquals(if (tamanho < 0) 2497L else tamanho, len)
            val buf = ByteArray(32768)
            assertEquals(2497, fonte.read(buf, 0, buf.size))
            for (i in 0 until 2497) assertEquals(((inicio + i) % 251).toByte(), buf[i])
            assertEquals(C.RESULT_END_OF_INPUT, fonte.read(buf, 0, buf.size))
        } finally { fonte.close() }
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun pedidoAbertoTerminaNoUltimoByteConhecidoAcimaDe4GiB() {
        guardar()
        lerCauda()
        assertEquals(listOf(cauda), pedidos)
    }

    @Test fun diretaLembraSomenteOTamanhoNaSessao() {
        direto = true
        guardar()
        lerCauda()
        assertEquals(listOf(cauda), pedidos)
        assertNull(destinos.buscar(chave))
        assertEquals(-1L, destinos.tamanhoDe("$chave?outra=1"))
        assertEquals(-1L, DestinosAddon { agora }.tamanhoDe(chave))
        destinos.esquecer(chave)
        assertEquals(-1L, destinos.tamanhoDe(chave))
    }

    @Test fun redirectNoMesmoHostVoltaSempreAoOriginalComOFimLimitado() {
        mesmoHost = true
        guardar()
        agora += DestinosAddon.VALIDADE_MS - 1
        lerCauda()
        assertEquals(listOf("/video", "/midia"), caminhos)
        assertEquals(List(2) { cauda }, pedidos)
        assertNull(destinos.buscar(chave))
        agora++
        assertEquals(-1L, destinos.tamanhoDe(chave))
        tamanhoNovo = total + 10
        val f = fonte()
        try { assertEquals(2L, f.open(pedido(total + 1, 2))) } finally { f.close() }
        assertEquals(tamanhoNovo, destinos.tamanhoDe(chave))
    }

    @Test fun tamanhoDiferenteNaDiretaNaoEntregaArquivoMaisCurtoNemMaisLongo() {
        direto = true
        val primeira = fonte()
        try { primeira.open(pedido(0, 2)) } finally { primeira.close() }
        for (outro in listOf(total - 1, total + 1)) {
            tamanhoNovo = outro
            pedidos.clear()
            val f = fonte()
            try {
                val e = assertThrows(FalhaDownloadParalelo::class.java) { f.open(pedido(inicio)) }
                assertTrue(e.cause?.message.orEmpty().contains("total="))
            } finally { f.close() }
            assertEquals(List(3) { cauda }, pedidos)
            assertEquals(total, destinos.tamanhoDe(chave))
            assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
        }
    }

    @Test fun primeiraFaixaInvalidaOuSemRangeNaoEnvenenaOTamanhoDireto() {
        direto = true
        val f = fonte()
        cabecalho = "bytes 1-2/$total"
        try { assertThrows(IOException::class.java) { f.open(pedido(0, 2)) } } finally { f.close() }
        assertEquals(-1L, destinos.tamanhoDe(chave))
        cabecalho = "bytes 0-1/*"
        val incerta = fonte()
        try { assertEquals(2L, incerta.open(pedido(0, 2))) } finally { incerta.close() }
        assertEquals(-1L, destinos.tamanhoDe(chave))
        cabecalho = null
        novoSemRange = true
        val semRange = fonte()
        tamanhoNovo = 100
        try { assertEquals(2L, semRange.open(pedido(0, 2))) } finally { semRange.close() }
        assertEquals(-1L, destinos.tamanhoDe(chave))
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun cancelamentoAoValidarOPrimeiroCabecalhoNaoPublicaOTamanho() {
        direto = true
        val f = fonte()
        aoLerFaixa = { f.close() }
        try {
            assertThrows(java.io.InterruptedIOException::class.java) { f.open(pedido(0, 2)) }
        } finally { f.close() }
        assertEquals(listOf("bytes=0-1"), pedidos)
        assertEquals(-1L, destinos.tamanhoDe(chave))
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun respostaDiretaAtrasadaNaoSubstituiTamanhoDeRenovacaoConcorrente() {
        direto = true
        guardar()
        aoConsultar = { destinos.lembrar(chave, URL(chave), total + 1) }
        val f = fonte()
        try { assertThrows(IOException::class.java) { f.open(pedido(inicio)) } } finally { f.close() }
        assertEquals(total + 1, destinos.tamanhoDe(chave))
        assertNull(destinos.buscar(chave))
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun renovacaoQueTerminaNoMesmoHostNaoReutilizaORedirect() {
        guardar()
        renovar = true
        mesmoHost = true
        lerCauda()
        assertEquals(List(3) { cauda }, pedidos)
        assertNull(destinos.buscar(chave))
        assertEquals(total, destinos.tamanhoDe(chave))
        caminhos.clear()
        lerCauda()
        assertEquals(listOf("/video", "/midia"), caminhos)
    }

    @Test fun renovarMantemOTetoNoAddonENoNovoCdn() {
        guardar()
        renovar = true
        lerCauda()
        assertEquals(List(3) { cauda }, pedidos)
        assertEquals("novo.invalid", destinos.buscar(chave)?.host)
    }

    @Test fun janelaMaiorQueOArquivoParaNoEofSemMascararLeituraCurta() {
        guardar()
        lerCauda(32768)
        assertEquals(listOf(cauda), pedidos)
        val f = fonte()
        try {
            assertEquals(17L, f.open(pedido(inicio, 17)))
            val bytes = ByteArray(32)
            assertEquals(17, f.read(bytes, 0, bytes.size))
            assertEquals(C.RESULT_END_OF_INPUT, f.read(bytes, 0, bytes.size))
            assertEquals("bytes=$inicio-${inicio + 16}", pedidos.last())
        } finally { f.close() }
    }

    @Test fun noEofOuAlemDeleNaoEnviaFaixaInvertida() {
        guardar()
        val f = fonte()
        try {
            assertEquals(0L, f.open(pedido(total)))
            assertEquals(C.RESULT_END_OF_INPUT, f.read(ByteArray(1), 0, 1))
        } finally { f.close() }
        try {
            f.open(pedido(total + 1))
            fail("posicao alem do fim aceita")
        } catch (e: IOException) {
            assertTrue(DataSourceException.isCausedByPositionOutOfRange(e))
        } finally { f.close() }
        assertTrue(pedidos.isEmpty())
    }

    @Test fun tamanhoVencidoOuDeOutraChaveNaoRestringeONovoArquivo() {
        guardar()
        assertEquals(-1L, destinos.tamanhoDe("$chave?outro=1"))
        agora += DestinosAddon.VALIDADE_MS
        assertNull(destinos.buscar(chave))
        assertEquals(-1L, destinos.tamanhoDe(chave))
        renovar = true
        tamanhoNovo = total + 100
        val f = fonte()
        try { assertEquals(2L, f.open(pedido(total + 1, 2))) } finally { f.close() }
        assertEquals(List(2) { "bytes=${total + 1}-${total + 2}" }, pedidos)
        assertEquals(tamanhoNovo, destinos.tamanhoDe(chave))
    }

    @Test fun totalDiferenteNaRenovacaoNaoMisturaArquivosNemReiniciaORetry() {
        for (semRange in listOf(false, true)) {
            renovar = false
            guardar()
            renovar = true
            novoSemRange = semRange
            tamanhoNovo = total + 1
            val f = fonte()
            try {
                f.open(pedido(inicio))
                fail("aceitou outro arquivo na renovacao")
            } catch (e: FalhaDownloadParalelo) {
                assertTrue(e.cause?.message.orEmpty().contains("total="))
            } finally { f.close() }
            assertEquals(List(7) { cauda }, pedidos) // destino guardado + 3 pares addon/CDN
            assertNull(destinos.buscar(chave))
            assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
        }
    }

    @Test fun corpoCurtoNoUltimoByteContinuaSendoErro() {
        guardar()
        truncar = true
        val f = fonte()
        try {
            assertEquals(2497L, f.open(pedido(inicio)))
            val bytes = ByteArray(32768)
            assertEquals(2496, f.read(bytes, 0, bytes.size))
            assertThrows(java.io.EOFException::class.java) { f.read(bytes, 0, bytes.size) }
        } finally { f.close() }
        assertEquals(listOf(cauda), pedidos)
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun falhaAntigaNaoApagaNemSobrescreveDestinoRenovadoDuranteAConexao() {
        guardar()
        renovar = true
        aoConsultar = { destinos.lembrar(chave, URL("https://concorrente.invalid/f"), total) }
        lerCauda()
        assertEquals("concorrente.invalid", destinos.buscar(chave)?.host)
        assertEquals(List(3) { cauda }, pedidos)
    }

    @Test fun trocaConcorrenteDeTamanhoBloqueiaEntregaDaRespostaAntiga() {
        guardar()
        renovar = true
        aoConsultar = { destinos.lembrar(chave, URL("https://concorrente.invalid/f"), total + 100) }
        val f = fonte()
        try {
            assertThrows(IOException::class.java) { f.open(pedido(inicio)) }
        } finally { f.close() }
        assertEquals(total + 100, destinos.tamanhoDe(chave))
        assertEquals("concorrente.invalid", destinos.buscar(chave)?.host)
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun continuaRecusandoExtremosIncorretosMesmoPedindoAFaixaCerta() {
        guardar()
        for ((resposta, motivo) in listOf(
            "bytes ${inicio - 1}-${total - 1}/$total" to "inicio=",
            "bytes $inicio-$total/$total" to "fim=",
            "texto-privado/$total" to "sintaxe",
        )) {
            cabecalho = resposta
            val f = fonte()
            try {
                f.open(pedido(inicio))
                fail("Content-Range invalido aceito")
            } catch (e: FalhaDownloadParalelo) {
                val mensagem = e.cause?.message.orEmpty()
                assertTrue(mensagem, mensagem.contains(motivo))
                assertFalse(mensagem.contains("texto-privado"))
                assertFalse(mensagem.contains(".invalid"))
            } finally { f.close() }
        }
        assertTrue(pedidos.all { it == cauda })
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }
}
