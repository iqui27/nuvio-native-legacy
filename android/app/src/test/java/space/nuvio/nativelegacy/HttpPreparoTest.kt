package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.TransferListener
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertThrows
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.IOException
import java.io.InterruptedIOException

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
}
