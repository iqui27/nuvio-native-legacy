package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.HttpDataSource
import androidx.media3.datasource.TransferListener
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertThrows
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.IOException
import java.io.InterruptedIOException
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit
import java.util.concurrent.TimeoutException
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicInteger

class HttpPreparoTest {
    private val spec = DataSpec.Builder().setUri(Uri.parse("https://media.example/movie.mkv")).build()
    private val eventos = mutableListOf<String>()
    private var falharAoAbrir = false
    private var falharAoFechar = false
    private var disponivel = true
    private val http = DataSource.Factory {
        object : DataSource {
            override fun open(dataSpec: DataSpec): Long {
                eventos.add("abrir")
                if (falharAoAbrir) throw IOException("open")
                return 1L
            }
            override fun close() {
                eventos.add("fechar")
                if (falharAoFechar) throw IOException("close")
            }
            override fun read(buffer: ByteArray, offset: Int, length: Int) = -1
            override fun getUri(): Uri = spec.uri
            override fun addTransferListener(listener: TransferListener) {}
        }
    }
    private val preparo = HttpPreparo(http, {
        eventos.add("reservar")
        if (disponivel) AutoCloseable { eventos.add("liberar") } else null
    }, { eventos.add("cancelar") })

    @Test fun semVagaCancelaUmaVezSemAbrirNemRepetir() {
        disponivel = false
        val pedido = preparo.createDataSource()
        assertThrows(InterruptedIOException::class.java) { pedido.open(spec) }
        pedido.close()
        disponivel = true
        assertThrows(InterruptedIOException::class.java) { preparo.createDataSource().open(spec) }
        assertFalse(preparo.adotar())
        assertEquals(listOf("reservar", "cancelar"), eventos)
    }

    @Test fun adocaoNaoSoltaUmaConexaoQueAindaEstaAberta() {
        val pedido = preparo.createDataSource()
        pedido.open(spec)
        assertTrue(preparo.adotar())
        assertEquals(listOf("reservar", "abrir"), eventos)
        pedido.close()
        pedido.close()
        // Após o Play esta origem já não concorre como preparo.
        pedido.open(spec)
        pedido.close()
        assertEquals(listOf("reservar", "abrir", "fechar", "liberar", "abrir", "fechar"), eventos)
    }

    @Test fun falhaDeAberturaFechaAntesDeLiberarESemPerderACausa() {
        falharAoAbrir = true
        falharAoFechar = true
        val pedido = preparo.createDataSource()
        val erro = assertThrows(IOException::class.java) { pedido.open(spec) }
        assertEquals("open", erro.message)
        pedido.close()
        assertEquals(listOf("reservar", "abrir", "fechar", "liberar"), eventos)
    }

    @Test fun mesmoComFalhaAoFecharDevolveAVagaUmaVez() {
        val pedido = preparo.createDataSource()
        pedido.open(spec)
        falharAoFechar = true
        assertThrows(IOException::class.java) { pedido.close() }
        pedido.close()
        assertEquals(listOf("reservar", "abrir", "fechar", "liberar"), eventos)
    }

    // DASH ou HLS com áudio separado: dois leitores do mesmo preparo.
    @Test fun doisLeitoresSimultaneosCobramUmaVagaCadaSemCancelar() {
        val pedidos = mutableListOf<Boolean>()
        var livres = 2
        var cancelou = false
        val duplo = HttpPreparo(http, { outra ->
            pedidos.add(outra)
            if (livres > 0) { livres--; AutoCloseable { livres++ } } else null
        }, { cancelou = true })
        val video = duplo.createDataSource()
        val audio = duplo.createDataSource()
        video.open(spec)
        audio.open(spec)
        assertEquals(listOf(false, true), pedidos)
        assertEquals(0, livres)
        video.close()
        audio.close()
        assertEquals(2, livres)
        assertFalse(cancelou)
        assertTrue(duplo.adotar())
    }

    private fun esperandoVaga(vagas: Int = 1, doisLeitores: Boolean = true, soltar: (HttpPreparo, DataSource) -> Unit) {
        val livres = AtomicInteger(vagas)
        val cancelou = AtomicBoolean()
        val duplo = HttpPreparo(http, {
            if (livres.getAndUpdate { maxOf(it - 1, 0) } > 0) AutoCloseable { livres.incrementAndGet() } else null
        }, { cancelou.set(true) }, doisLeitores)
        val video = duplo.createDataSource()
        val audio = duplo.createDataSource()
        video.open(spec)
        val fio = Executors.newSingleThreadExecutor()
        try {
            val pedido = fio.submit<Long> { audio.open(spec) }
            assertThrows(TimeoutException::class.java) { pedido.get(250, TimeUnit.MILLISECONDS) }
            assertEquals(vagas - 1, livres.get())
            soltar(duplo, video)
            assertEquals(1L, pedido.get(5, TimeUnit.SECONDS))
            audio.close()
            video.close()
            assertEquals(vagas, livres.get())
            assertFalse(cancelou.get())
        } finally { fio.shutdownNow() }
    }

    @Test fun semSegundaVagaOLeitorEsperaOPrimeiroFechar() = esperandoVaga { _, video -> video.close() }

    // O preparo do Próximo coexiste com o vídeo atual: mesmo com vaga livre o
    // segundo leitor não a tira dele.
    @Test fun comVideoTocandoOSegundoLeitorNaoTomaOutraVaga() =
        esperandoVaga(vagas = 2, doisLeitores = false) { _, video -> video.close() }

    @Test fun oPlayLiberaOLeitorQueEsperava() = esperandoVaga { duplo, _ -> assertTrue(duplo.adotar()) }

    @Test fun cancelarOLeitorQueEsperaNaoCancelaOPreparo() {
        var livres = 1
        var cancelou = false
        val duplo = HttpPreparo(http, { if (livres > 0) { livres--; AutoCloseable { livres++ } } else null },
            { cancelou = true })
        val video = duplo.createDataSource()
        video.open(spec)
        val fio = Executors.newSingleThreadExecutor()
        val erro = fio.submit<Throwable?> {
            try { duplo.createDataSource().open(spec); null } catch (e: Throwable) { e }
        }
        assertThrows(TimeoutException::class.java) { erro.get(250, TimeUnit.MILLISECONDS) }
        fio.shutdownNow()
        assertTrue(fio.awaitTermination(5, TimeUnit.SECONDS))
        video.close()
        assertEquals(1, livres)
        assertFalse(cancelou)
    }

    /** O addon redireciona para o CDN. O HTTP do Media3 repete isso por abertura. */
    private class RedeAddon(val total: Long = 50L shl 20) {
        val pedidos = mutableListOf<String>()
        var cdn = "cdn1.example"
        var recusa = ""
        var clipe = ""
        var interrompe = false
        var abertas = 0
        val fabrica = DataSource.Factory { Fonte() }

        inner class Fonte : HttpDataSource {
            private var atual: Uri? = null
            private var corpo = 0L
            private var de = 0L
            override fun open(dataSpec: DataSpec): Long {
                assertEquals("a conexão anterior precisa fechar antes", 0, abertas)
                val pedido = dataSpec.uri.host!!
                pedidos.add(pedido)
                if (interrompe) throw IOException(InterruptedIOException("cancelado"))
                val host = if (pedido == "addon.example") cdn else pedido
                if (host == recusa) throw IOException("403")
                abertas++
                atual = Uri.parse("https://$host/f?token=x")
                val tamanho = if (host == clipe) 5000L else total
                de = dataSpec.position; corpo = tamanho
                return tamanho - de
            }
            override fun close() { if (atual != null) { abertas--; atual = null } }
            override fun read(buffer: ByteArray, offset: Int, length: Int) = -1
            override fun getUri(): Uri? = atual
            override fun getResponseCode() = if (de > 0L) 206 else 200
            override fun getResponseHeaders(): Map<String, List<String>> =
                if (de > 0L) mapOf("Content-Range" to listOf("bytes $de-${corpo - 1}/$corpo")) else emptyMap()
            override fun setRequestProperty(name: String, value: String) {}
            override fun clearRequestProperty(name: String) {}
            override fun clearAllRequestProperties() {}
            override fun addTransferListener(listener: TransferListener) {}
        }
    }
    private val link = "https://addon.example/play/abc"
    private fun abrir(fonte: DataSource, pos: Long) {
        fonte.open(DataSpec.Builder().setUri(Uri.parse(link)).setPosition(pos).build())
        fonte.close()
    }
    private fun preparoDe(rede: RedeAddon, destinos: DestinosAddon, vagas: AtomicInteger = AtomicInteger()) =
        HttpPreparo(rede.fabrica, { vagas.incrementAndGet(); AutoCloseable { vagas.decrementAndGet() } },
            { throw AssertionError("preparo cancelado") }, destinos = destinos)

    @Test fun oRedirecionamentoDoAddonEPagoUmaVezPorPreparo() {
        val rede = RedeAddon()
        val vagas = AtomicInteger()
        val destinos = DestinosAddon { 0L }
        val fonte = preparoDe(rede, destinos, vagas).createDataSource()
        // Cabeçalho, índice no fim e a volta ao início, como o MKV no Media3.
        abrir(fonte, 0L); abrir(fonte, 49L shl 20); abrir(fonte, 5000L)
        assertEquals(listOf("addon.example", "cdn1.example", "cdn1.example"), rede.pedidos)
        assertEquals(rede.total, destinos.tamanhoDe(link))
        assertEquals(0, vagas.get())
    }

    @Test fun cdnQueRecusaOuTrocaDeArquivoVoltaUmaVezAoAddon() {
        for (troca in listOf(false, true)) {
            val rede = RedeAddon()
            val vagas = AtomicInteger()
            val destinos = DestinosAddon { 0L }
            val fonte = preparoDe(rede, destinos, vagas).createDataSource()
            abrir(fonte, 0L)
            if (troca) rede.clipe = "cdn1.example" else rede.recusa = "cdn1.example"
            rede.cdn = "cdn2.example"
            rede.pedidos.clear()
            abrir(fonte, 1000L); abrir(fonte, 2000L)
            assertEquals(listOf("cdn1.example", "addon.example", "cdn2.example"), rede.pedidos)
            assertEquals(0, vagas.get()); assertEquals(0, rede.abertas)
        }
    }

    @Test fun cancelarNoDestinoNaoRepeteNoAddon() {
        val rede = RedeAddon()
        val fonte = preparoDe(rede, DestinosAddon { 0L }).createDataSource()
        abrir(fonte, 0L)
        rede.interrompe = true
        rede.pedidos.clear()
        assertThrows(IOException::class.java) { abrir(fonte, 1000L) }
        assertEquals(listOf("cdn1.example"), rede.pedidos)
    }

    @Test fun linkDiretoNaoGanhaTamanhoSemAConferenciaDaAdocao() {
        val rede = RedeAddon().apply { cdn = "addon.example" }
        val destinos = DestinosAddon { 0L }
        abrir(preparoDe(rede, destinos).createDataSource(), 0L)
        assertEquals(-1L, destinos.tamanhoDe(link))
        assertEquals(null, destinos.buscar(link))
    }
}
