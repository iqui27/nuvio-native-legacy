package space.nuvio.nativelegacy

import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultHttpDataSource
import org.junit.Assert.*
import org.junit.Test
import java.io.Closeable
import java.io.InterruptedIOException

class PrefixoTest {
    private class Caso(
        val perfil: String = "normal",
        cache: Boolean = false,
        chave: String? = null,
    ) : Closeable {
        val servidor = Servidor(0, 0, perfil)
        val carga = CargaPlayer()
        val http = DefaultHttpDataSource.Factory()
        val preparo = HttpPreparo(http, MediaHttpBudget::tryAcquirePreload) { error("vaga") }
        val origem = OrigemPlayer(if (cache) DataSource.Factory { preparo.createDataSource() } else preparo,
            carga, true)
        val leitor = origem.createDataSource()
        val eventos = Contador()
        val spec = DataSpec.Builder().setUri(servidor.uri).setKey(chave).build()
        val pedidos get() = servidor.pedidos.map { it.inicio }
        init {
            leitor.addTransferListener(eventos)
            leitor.open(spec)
            check(preparo.adotar())
            publicar(origem, false, 0, false, false, false)
            origem.fabrica = ParaleloDataSource.Factory(null, emptyMap(), http)
        }
        fun ler(inicio: Long, n: Int) {
            val b = ByteArray(n + 6) { 17 }
            var i = 0
            while (i < n) {
                val r = leitor.read(b, 3 + i, n - i)
                assertTrue(r > 0)
                i += r
            }
            val esperado = Midia.pacote(inicio, n)
            if (inicio == 0L && perfil == "invalido") esperado[0] = 0
            assertArrayEquals(esperado, b.copyOfRange(3, n + 3))
            assertTrue(b.take(3).all { it == 17.toByte() } && b.takeLast(3).all { it == 17.toByte() })
        }
        override fun close() {
            try { leitor.close() } finally { servidor.close() }
            assertEquals(0, servidor.erros.get())
            assertEquals(0, eventos.abertos)
            assertEquals(0, MediaHttpBudget.active())
            assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
        }
    }

    @Test fun atendeSemOutroReadSerialNemPedidoAntecipado() {
        Caso().use {
            it.ler(0, 4)
            assertTrue(it.eventos.serial in 760..4096)
            assertEquals(0, it.leitor.read(ByteArray(0), 0, 0))
            it.ler(4, 756)
            assertEquals(1, it.eventos.chamadas)
            assertEquals(it.eventos.serial, it.eventos.fisicos)
            assertEquals(listOf(0L), it.pedidos)
        }
    }

    @Test fun esgotarPrefixoReabreSomenteNoProximoByte() {
        Caso().use {
            it.ler(0, 4)
            val n = it.eventos.serial
            it.ler(4, n - 4)
            assertEquals(listOf(0L), it.pedidos)
            it.ler(n.toLong(), 600)
            assertEquals(listOf(0L, n.toLong()), it.pedidos)
            assertEquals(n + 600, it.eventos.fisicos)
        }
    }

    @Test fun cancelarComSobraImpedeEntrega() {
        Caso().use {
            it.ler(0, 4)
            it.carga.cancelada = true
            assertThrows(InterruptedIOException::class.java) { it.ler(4, 2) }
            assertEquals(listOf(0L), it.pedidos)
        }
    }

    @Test fun reabrirOutraPosicaoDescartaSobra() {
        Caso().use {
            it.ler(0, 4)
            it.leitor.close()
            it.leitor.open(it.spec.subrange(5050))
            it.ler(5050, 100)
            assertEquals(listOf(0L, 5050L), it.pedidos)
        }
    }

    @Test fun mudarRedeDescartaSobra() {
        Caso().use {
            it.ler(0, 4)
            val antes = redeLivre
            try {
                redeLivre++
                it.ler(4, 400)
                assertEquals(listOf(0L, 4L), it.pedidos)
            } finally { redeLivre = antes }
        }
    }

    @Test fun mudarFabricaDescartaSobra() {
        Caso().use {
            it.ler(0, 4)
            it.origem.fabrica = ParaleloDataSource.Factory(null, emptyMap(), it.http)
            it.ler(4, 200)
            assertEquals(listOf(0L, 4L), it.pedidos)
        }
    }

    @Test fun assinaturaErradaReabreNoByteLogico() {
        Caso("invalido").use {
            it.ler(0, 4)
            it.ler(4, 64)
            assertEquals(listOf(0L, 4L), it.pedidos)
            assertEquals(it.eventos.serial + 64, it.eventos.fisicos)
        }
    }

    @Test fun cacheNaoAtiva() {
        Caso(cache = true).use {
            it.ler(0, 4)
            assertEquals(0, it.eventos.serial)
            assertEquals(listOf(0L, 0L), it.pedidos)
        }
    }

    @Test fun chaveExplicitaNaoAtiva() {
        Caso(chave = "controle").use {
            it.ler(0, 4)
            it.ler(4, 1)
            assertEquals(4, it.eventos.serial)
            assertEquals(listOf(0L, 4L), it.pedidos)
        }
    }

    @Test fun primeiroPedidoMaiorQueQuatroNaoAtiva() {
        Caso().use {
            it.ler(0, 8)
            it.ler(8, 1)
            assertEquals(8, it.eventos.serial)
            assertEquals(listOf(0L, 8L), it.pedidos)
        }
    }
}
