package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.datasource.DataSpec
import org.junit.Assert.*
import org.junit.Test
import java.io.IOException
import java.io.InputStream
import java.io.InterruptedIOException
import java.net.HttpURLConnection
import java.util.concurrent.CopyOnWriteArrayList
import java.util.concurrent.CountDownLatch
import java.util.concurrent.ExecutorService
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicLong

/** Fake HTTP server. The initial 206 headers arrive before the first body byte. */
class ContinuacaoPreparoTest {
    private val destino = Uri.parse("https://media.invalid/arquivo")
    private val original = DataSpec.Builder().setUri(Uri.parse("https://origin.invalid/item"))
        .setPosition(465_520L).setLength(7_957_625L + 9 * MIB)
        .setHttpRequestHeaders(mapOf("X-Fixture" to "one")).build()

    private fun pedido(antecipar: Boolean) =
        ParaleloDataSource.continuarPreparo(original, destino, 7_957_625L, antecipar)

    private class Servidor(val inicio: Long, val invalido: Boolean = false,
                           conexoes: Int = 3, val tamanho: Long = 9 * MIB) {
        val faixas = CopyOnWriteArrayList<Long>()
        val bloqueado = CountDownLatch(1)
        val liberar = CountDownLatch(1)
        val paralelos = CountDownLatch(2)
        val quarto = CountDownLatch(1)
        val primeiroParalelo = AtomicLong()
        val recebidos = AtomicLong()
        val fonte = ParaleloDataSource(null, mapOf("X-Fixture" to "one"), conexoes, novaConexao = { url ->
            object : HttpURLConnection(url) {
                private val intervalo by lazy { getRequestProperty("Range").removePrefix("bytes=") }
                private val de by lazy { intervalo.substringBefore('-').toLong() }
                private val ate by lazy { intervalo.substringAfter('-').toLong() }
                override fun connect() {}
                override fun disconnect() {}
                override fun usingProxy() = false
                override fun getResponseCode() = HTTP_PARTIAL
                override fun getContentLengthLong() = ate - de + 1
                override fun getHeaderField(name: String?): String? =
                    if (name == "Content-Range") "bytes ${if (invalido) de + 1 else de}-$ate/${inicio + tamanho}"
                    else null

                override fun getInputStream(): InputStream {
                    assertEquals("one", getRequestProperty("X-Fixture"))
                    faixas.add(de)
                    if (de == inicio + 9 * MIB) quarto.countDown()
                    if (de != inicio) {
                        primeiroParalelo.compareAndSet(0, System.nanoTime())
                        paralelos.countDown()
                    }
                    return object : InputStream() {
                        var pos = de
                        override fun read(): Int = error("unexpected single-byte read")
                        override fun read(b: ByteArray, off: Int, len: Int): Int {
                            if (pos > ate) return -1
                            if (pos == inicio) bloqueado.countDown()
                            try {
                                if (!liberar.await(3, TimeUnit.SECONDS)) throw IOException("fixture timeout")
                            } catch (_: InterruptedException) { throw InterruptedIOException() }
                            val n = minOf(len.toLong(), ate - pos + 1).toInt()
                            b.fill(((de - inicio) / MIB).toByte(), off, off + n)
                            pos += n
                            recebidos.addAndGet(n.toLong())
                            return n
                        }
                    }
                }
            }
        })

        fun encerrar() {
            // close() cancela sem bloquear o player. Um worker pode já estar
            // devolvendo a própria vaga no finally ao sair da fila.
            val pool = fonte.javaClass.getDeclaredField("exec").apply { isAccessible = true }
                .get(fonte) as? ExecutorService
            try { fonte.close() } finally { liberar.countDown() }
            if (pool != null) assertTrue(pool.awaitTermination(2, TimeUnit.SECONDS))
            assertEquals(0, MediaHttpBudget.active())
        }
    }

    private fun medir(antecipar: Boolean) {
        val spec = pedido(antecipar)
        assertEquals(8_423_145L, spec.position)
        assertEquals(original.uri.toString(), spec.key)
        assertEquals(original.httpRequestHeaders, spec.httpRequestHeaders)
        assertSame(destino, spec.uri)
        val servidor = Servidor(spec.position)
        val leitor = Executors.newSingleThreadExecutor()
        val b = ByteArray(64 * 1024)
        val t0 = System.nanoTime()
        try {
            assertEquals(9 * MIB, servidor.fonte.open(spec))
            val leitura = leitor.submit<Int> { servidor.fonte.read(b, 0, 1) }
            assertTrue(servidor.bloqueado.await(2, TimeUnit.SECONDS))
            // Same simulated latency in both arms. The assertions use the
            // handshake, not an absolute timing threshold.
            Thread.sleep(120)
            if (antecipar) assertTrue(servidor.paralelos.await(2, TimeUnit.SECONDS))
            assertEquals(if (antecipar) 3 else 1, servidor.faixas.size)
            assertEquals(servidor.faixas.size, MediaHttpBudget.active())
            assertEquals(0L, servidor.recebidos.get())
            servidor.liberar.countDown()
            assertEquals(1, leitura.get(2, TimeUnit.SECONDS))
            var n = 1L
            while (n < 9 * MIB) {
                val pedido = if (n == 1L) b.size - 1 else b.size
                val lidos = servidor.fonte.read(b, 0, pedido)
                assertTrue(lidos > 0)
                val faixa = when { n < MIB -> 0; n < 5 * MIB -> 1; else -> 5 }
                assertEquals(faixa.toByte(), b[0])
                assertEquals(faixa.toByte(), b[lidos - 1])
                n += lidos
                if (n < 128 * 1024 && !antecipar) assertEquals(1, servidor.faixas.size)
                if (n == 128L * 1024) assertTrue(servidor.paralelos.await(2, TimeUnit.SECONDS))
            }
            assertEquals(-1, servidor.fonte.read(b, 0, b.size))
            assertEquals(9 * MIB, servidor.recebidos.get())
            assertEquals(listOf(0L, MIB, 5 * MIB), servidor.faixas.map { it - spec.position }.sorted())
            println("continuacao=$antecipar inicio_workers_us=${(servidor.primeiroParalelo.get() - t0) / 1000} bytes=$n")
        } finally {
            leitor.shutdownNow()
            servidor.encerrar()
        }
    }

    @Test fun soAContinuacaoConfirmadaDisparaAntesDoPrimeiroByte() {
        medir(false)
        medir(true)
    }

    @Test fun quartaVagaEsperaOs128KiBMesmoNaContinuacao() {
        val aberto = original.buildUpon().setLength(androidx.media3.common.C.LENGTH_UNSET.toLong()).build()
        val spec = ParaleloDataSource.continuarPreparo(aberto, destino, 7_957_625L, true)
        val servidor = Servidor(spec.position, conexoes = 4, tamanho = 13 * MIB)
        val b = ByteArray(128 * 1024)
        try {
            assertEquals(13 * MIB, servidor.fonte.open(spec))
            assertTrue(servidor.paralelos.await(2, TimeUnit.SECONDS))
            assertFalse(servidor.quarto.await(120, TimeUnit.MILLISECONDS))
            assertEquals(3, MediaHttpBudget.active())
            servidor.liberar.countDown()
            assertEquals(b.size, servidor.fonte.read(b, 0, b.size))
            assertTrue(servidor.quarto.await(2, TimeUnit.SECONDS))
            assertEquals(4, servidor.faixas.size)
        } finally { servidor.encerrar() }
    }

    @Test fun naoSobrescreveDadosDoChamadorNemMarcaSemLeitura() {
        val proprio = Any()
        val s = original.buildUpon().setKey("key").setCustomData(proprio).build()
        val copia = ParaleloDataSource.continuarPreparo(s, destino, 1L, true)
        assertSame(proprio, copia.customData)
        assertEquals("key", copia.key)
        assertNull(ParaleloDataSource.continuarPreparo(original, destino, 0L, true).customData)
        assertNull(pedido(false).customData)
        val post = original.buildUpon().setHttpMethod(DataSpec.HTTP_METHOD_POST).build()
        assertNull(ParaleloDataSource.continuarPreparo(post, destino, 1L, true).customData)
    }

    @Test fun nemASondaInicialNemUmSeekHerdamADecisao() {
        val sonda = original.buildUpon().setPosition(0L).build()
        val seek = pedido(true).subrange(1024)
        for (spec in listOf(sonda, seek)) {
            val servidor = Servidor(spec.position)
            try {
                servidor.fonte.open(spec)
                assertFalse(servidor.paralelos.await(120, TimeUnit.MILLISECONDS))
                assertEquals(listOf(spec.position), servidor.faixas)
            } finally { servidor.encerrar() }
        }
    }

    @Test fun respostaComOffsetErradoNaoIniciaWorkers() {
        val spec = pedido(true)
        val servidor = Servidor(spec.position, invalido = true)
        try {
            servidor.fonte.open(spec)
            fail("invalid Content-Range accepted")
        } catch (_: IOException) {
            assertTrue(servidor.faixas.isEmpty())
        } finally { servidor.encerrar() }
    }

    @Test fun cancelarAntesDoPrimeiroByteDevolveAsVagasEConsomeAMarca() {
        val spec = pedido(true)
        val servidor = Servidor(spec.position)
        try {
            servidor.fonte.open(spec)
            assertTrue(servidor.paralelos.await(2, TimeUnit.SECONDS))
        } finally { servidor.encerrar() }
        val repeticao = Servidor(spec.position)
        try {
            repeticao.fonte.open(spec)
            assertFalse(repeticao.paralelos.await(120, TimeUnit.MILLISECONDS))
            assertEquals(listOf(spec.position), repeticao.faixas)
        } finally { repeticao.encerrar() }
    }

    private companion object { const val MIB = 1L shl 20 }
}
