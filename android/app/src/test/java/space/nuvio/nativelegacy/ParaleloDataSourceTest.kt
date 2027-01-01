package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.datasource.DataSpec
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.ByteArrayInputStream
import java.io.IOException
import java.io.InputStream
import java.io.InterruptedIOException
import java.util.concurrent.atomic.AtomicReference
import java.net.HttpURLConnection
import java.net.SocketTimeoutException
import java.net.URL
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicInteger
import java.util.concurrent.atomic.AtomicLong

class ParaleloDataSourceTest {

    @Test fun tailProbeAndThumbnailCompeteForTheSameFourConnectionLeases() {
        val active = AtomicInteger()
        val peak = AtomicInteger()
        val firstFour = CountDownLatch(4)
        val release = CountDownLatch(1)
        fun opened() { val n = active.incrementAndGet(); peak.accumulateAndGet(n, ::maxOf); firstFour.countDown() }
        val total = 50L shl 20
        val source = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFaixa(url, total) {
                private val closed = AtomicBoolean()
                init { opened() }
                override fun getInputStream(): InputStream {
                    assertTrue(release.await(5, TimeUnit.SECONDS))
                    return super.getInputStream()
                }
                override fun disconnect() {
                    if (closed.compareAndSet(false, true)) active.decrementAndGet()
                    super.disconnect()
                }
            }
        })
        val thumbnail = MediaHttpBudget.open(URL("https://thumb.example/frame"), "thumbnail", { url ->
            object : ConexaoFalsa(url) {
                private val closed = AtomicBoolean()
                init { opened() }
                override fun disconnect() { if (closed.compareAndSet(false, true)) active.decrementAndGet() }
            }
        })
        val worker = java.util.concurrent.Executors.newSingleThreadExecutor()
        val task = worker.submit<Long> {
            try {
                source.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://player.example/video.mkv"))
                    .setPosition(total - (3 shl 20)).build())
                val bytes = ByteArray(65536)
                var count = 0L
                while (true) { val n = source.read(bytes, 0, bytes.size); if (n < 0) break; count += n }
                count
            } finally { source.close() }
        }
        try {
            assertTrue(firstFour.await(5, TimeUnit.SECONDS))
            assertEquals(4, active.get())
            release.countDown()
            MediaHttpBudget.close(thumbnail)
            assertEquals(3L shl 20, task.get(10, TimeUnit.SECONDS))
            assertTrue(peak.get() <= 4)
        } finally {
            release.countDown(); source.close(); MediaHttpBudget.close(thumbnail)
            worker.shutdownNow(); worker.awaitTermination(5, TimeUnit.SECONDS)
        }
        assertEquals(4, MediaHttpBudget.available())
    }

    @Test fun diagnosticSingleConnectionBypassesTheParallelPoolForLargeFiles() {
        val opened = AtomicInteger()
        val source = ParaleloDataSource(null, emptyMap(), singleConnection = true,
            novaConexao = { url -> opened.incrementAndGet(); ConexaoFaixa(url, 12L shl 20) })
        try {
            source.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://player.example/movie.mp4")).build())
            val exec = ParaleloDataSource::class.java.getDeclaredField("exec").apply { isAccessible = true }
            assertEquals(null, exec.get(source))
            assertEquals(1, opened.get()) // real single streaming request, no extra probe/reopen
            assertTrue(source.read(ByteArray(1024), 0, 1024) > 0)
        } finally { source.close() }
        assertEquals(4, MediaHttpBudget.available())
    }
    private open class ConexaoFalsa(url: URL) : HttpURLConnection(url) {
        val desconectou = AtomicBoolean()
        override fun connect() = Unit
        override fun usingProxy(): Boolean = false
        override fun disconnect() { desconectou.set(true) }
        override fun getInputStream(): InputStream = ByteArrayInputStream(byteArrayOf(1))
        override fun getResponseCode(): Int = HTTP_OK
        override fun getResponseMessage(): String = "OK"
    }

    // Responde 206 honrando o Range pedido: devolve exatamente os bytes da
    // janela, como um servidor de Range de verdade.
    private open class ConexaoFaixa(url: URL, private val total: Long) : ConexaoFalsa(url) {
        private val pedidos = HashMap<String, String>()
        override fun setRequestProperty(key: String?, value: String?) {
            if (key != null && value != null) pedidos[key] = value
        }
        override fun getRequestProperty(key: String?): String? = pedidos[key]
        // Range invalido (ultimo < primeiro) e 416, como um servidor de verdade.
        override fun getResponseCode(): Int =
            if (fim() < ini()) HTTP_REQ_TOO_LONG else HTTP_PARTIAL
        override fun getContentLengthLong(): Long = fim() - ini() + 1
        override fun getHeaderField(name: String?): String? =
            if (name == "Content-Range") "bytes ${ini()}-${fim()}/$total" else super.getHeaderField(name)
        override fun getInputStream(): InputStream =
            ByteArrayInputStream(ByteArray((fim() - ini() + 1).toInt()))
        private fun ini(): Long = faixa().first
        private fun fim(): Long = faixa().second
        private fun faixa(): Pair<Long, Long> {
            val corpo = (pedidos["Range"] ?: "bytes=0-").removePrefix("bytes=")
            val ini = corpo.substringBefore('-').toLong()
            val fim = corpo.substringAfter('-', "")
            return ini to if (fim.isEmpty()) total - 1 else minOf(fim.toLong(), total - 1)
        }
    }

    @Test fun aberturaInicialRepeteFalhaDeConexaoComBackoffLimitado() {
        val aberturas = AtomicInteger()
        val conexoes = ArrayList<ConexaoFalsa>()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                val tentativa = aberturas.incrementAndGet()
                val c = if (tentativa < 3) object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = throw IOException("sem rota")
                } else ConexaoFalsa(url)
                conexoes += c
                c
            },
            dormir = { esperas += it })

        fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023)
        fonte.close()

        assertEquals(3, aberturas.get())
        assertEquals(listOf(250L, 750L), esperas)
        assertTrue(conexoes.take(2).all { it.desconectou.get() })
    }

    @Test fun http502DoResolvedorRepeteEDevolveAConexaoBoa() {
        val aberturas = AtomicInteger()
        val conexoes = ArrayList<ConexaoFalsa>()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                val tentativa = aberturas.incrementAndGet()
                val c = if (tentativa < 3) object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = HTTP_BAD_GATEWAY
                } else ConexaoFalsa(url)
                conexoes += c
                c
            },
            dormir = { esperas += it })

        val c = fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023)
        fonte.close()

        assertEquals(HttpURLConnection.HTTP_OK, c.responseCode)
        assertEquals(3, aberturas.get())
        assertEquals(listOf(ParaleloDataSource.ESPERA_5XX_MS, ParaleloDataSource.ESPERA_5XX_MS), esperas)
        assertTrue(conexoes.take(2).all { it.desconectou.get() })
    }

    @Test fun http502PersistenteDevolveOCodigoDepoisDeTresTentativas() {
        val aberturas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                aberturas.incrementAndGet()
                object : ConexaoFalsa(url) { override fun getResponseCode(): Int = HTTP_BAD_GATEWAY }
            },
            dormir = {})
        val c = fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023)
        fonte.close()
        assertEquals(HttpURLConnection.HTTP_BAD_GATEWAY, c.responseCode)
        assertEquals(3, aberturas.get())
    }

    @Test fun http404NaoRepete() {
        val aberturas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                aberturas.incrementAndGet()
                object : ConexaoFalsa(url) { override fun getResponseCode(): Int = HTTP_NOT_FOUND }
            },
            dormir = { throw AssertionError("404 nao deve esperar nem repetir") })
        val c = fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023)
        fonte.close()
        assertEquals(HttpURLConnection.HTTP_NOT_FOUND, c.responseCode)
        assertEquals(1, aberturas.get())
    }

    // Ignora o Range: 200 com o arquivo inteiro desde o byte 0, como o
    // video-downloads.googleusercontent.com dos links do PenguPlay.
    private class ConexaoSemRange(url: URL, private val total: Long, private val lidos: AtomicLong) : ConexaoFalsa(url) {
        override fun getResponseCode(): Int = HTTP_OK
        override fun getContentLengthLong(): Long = total
        override fun getInputStream(): InputStream = object : InputStream() {
            var p = 0L
            override fun read(): Int = if (p >= total) -1 else ((p++ % 251).toInt()).also { lidos.incrementAndGet() }
            override fun skip(n: Long): Long = 0L   // pior caso: skip nao anda
        }
    }

    @Test fun servidorSemRangeMarcaASessaoEPulaPequenoNoByteCerto() {
        val sessao = SessaoSemRange()
        val lidos = AtomicLong()
        val fonte = ParaleloDataSource(null, emptyMap(), semRange = sessao,
            novaConexao = { url -> ConexaoSemRange(url, 1L shl 20, lidos) })
        try {
            fonte.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://player.example/video.mkv"))
                .setPosition(1000).build())
            assertTrue(sessao.visto)
            val b = ByteArray(4)
            assertEquals(4, fonte.read(b, 0, 4))
            assertEquals((1000 % 251).toByte(), b[0])
            assertEquals((1003 % 251).toByte(), b[3])
        } finally { fonte.close() }
    }

    @Test fun servidorSemRangeFalhaLogoEmPuloGrandeSemBaixarNada() {
        val sessao = SessaoSemRange()
        val lidos = AtomicLong()
        val total = 26L shl 30
        val fonte = ParaleloDataSource(null, emptyMap(), semRange = sessao,
            novaConexao = { url -> ConexaoSemRange(url, total, lidos) })
        try {
            fonte.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://player.example/video.mkv"))
                .setPosition(total - (4 shl 20)).build())
            throw AssertionError("pulo de GBs sem Range deveria falhar")
        } catch (e: ServidorSemRange) {
            assertEquals(total - (4 shl 20), e.posicao)
        } finally { fonte.close() }
        assertTrue(sessao.visto)
        assertEquals(0L, lidos.get())
        assertEquals(4, MediaHttpBudget.available())
    }

    @Test fun servidorComRangeNaoMarcaASessao() {
        val sessao = SessaoSemRange()
        val fonte = ParaleloDataSource(null, emptyMap(), semRange = sessao,
            novaConexao = { url -> ConexaoFaixa(url, 12L shl 20) })
        try {
            fonte.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://player.example/video.mkv")).build())
            assertFalse(sessao.visto)
        } finally { fonte.close() }
    }

    @Test fun timeoutDeSocketTambemRecebeTresTentativas() {
        val aberturas = AtomicInteger()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int {
                        aberturas.incrementAndGet()
                        throw SocketTimeoutException("timeout")
                    }
                }
            },
            dormir = { esperas += it })

        try {
            fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023)
        } catch (e: FalhaDownloadParalelo) {
            assertTrue(e.cause is SocketTimeoutException)
        }
        finally { fonte.close() }

        assertEquals(3, aberturas.get())
        assertEquals(listOf(250L, 750L), esperas)
    }

    @Test fun closeNaoDevolveCabecalhoObsoleto() {
        lateinit var fonte: ParaleloDataSource
        fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFalsa(url) {
                override fun getResponseCode(): Int { fonte.close(); return HTTP_OK }
            }
        }, dormir = { throw AssertionError("cancelamento nao deve repetir") })
        try {
            fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 3)
            throw AssertionError("devolveu conexao depois de close")
        } catch (_: InterruptedIOException) {} finally { fonte.close() }
    }

    @Test fun closeCancelaLeituraUnicaMesmoSeSocketDevolverBytes() {
        val fonte = ParaleloDataSource(null, emptyMap())
        val entrada = ParaleloDataSource::class.java.getDeclaredField("unicaIn")
        entrada.isAccessible = true
        entrada.set(fonte, object : InputStream() {
            override fun read(): Int { fonte.close(); return 1 }
        })
        try {
            fonte.read(ByteArray(1), 0, 1)
            throw AssertionError("entregou bytes depois de close")
        } catch (_: InterruptedIOException) {} finally { fonte.close() }
        assertEquals(0, ParaleloDataSource.Estat.conexoes.get())
    }

    @Test fun pedacoRepeteConnectEDesconectaAntesDoBackoff() {
        val aberturas = AtomicInteger()
        val conexoes = ArrayList<ConexaoFalsa>()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            val tentativa = aberturas.incrementAndGet()
            val c = object : ConexaoFalsa(url) {
                override fun getResponseCode(): Int =
                    if (tentativa < 3) throw IOException("sem rota") else HTTP_PARTIAL
                override fun getInputStream(): InputStream = ByteArrayInputStream(byteArrayOf(1, 2, 3, 4))
                override fun getContentLengthLong(): Long = 4
            }
            conexoes += c
            c
        }, dormir = {
            assertTrue(conexoes.last().desconectou.get())
            assertEquals(0, ParaleloDataSource.Estat.conexoes.get())
            esperas += it
        })
        val baixar = ParaleloDataSource::class.java.getDeclaredMethod("baixar",
            URL::class.java, Long::class.javaPrimitiveType, Long::class.javaPrimitiveType)
        baixar.isAccessible = true
        try {
            val dados = baixar.invoke(fonte, URL("https://example.invalid/video.mkv"), 0L, 3L) as ByteArray
            assertEquals(listOf<Byte>(1, 2, 3, 4), dados.toList())
        } finally { fonte.close() }
        assertEquals(3, aberturas.get())
        assertEquals(listOf(250L, 750L), esperas)
        assertTrue(conexoes.all { it.desconectou.get() })
        assertEquals(0, ParaleloDataSource.Estat.conexoes.get())
    }

    @Test fun janelaPequenaUsaConexaoUnicaSemPool() {
        // Buraco pequeno do seek-cache: 2 bytes num arquivo de 24 GB. Sobra da
        // regressao do paralelo: o reopen em offset-2 com 0 MB restante.
        val aberturas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            aberturas.incrementAndGet()
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("janela pequena nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        val pos = 613230488L
        val len = fonte.open(DataSpec.Builder()
            .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
            .setPosition(pos)
            .setLength(2L)
            .build())
        assertEquals(2L, len)
        assertEquals(1, aberturas.get())      // uma conexao, nenhum reopen
        assertEquals(null, exec.get(fonte))   // sem pool
        val buf = ByteArray(2)
        assertEquals(2, fonte.read(buf, 0, 2))
        assertEquals(0, buf[0].toInt() and 0xFF)
        assertEquals(C.RESULT_END_OF_INPUT.toLong(), fonte.read(buf, 0, 2).toLong())
        fonte.close()
    }

    private fun lerBuracoDeCache(conectar: (URL) -> HttpURLConnection) {
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = conectar)
        try {
            val spec = DataSpec.Builder().setUri(android.net.Uri.parse("https://cdn.invalid/v"))
                .setPosition(1000).setLength(16).build()
            assertEquals(16L, fonte.open(spec))
            val buf = ByteArray(32768) { 42 }
            assertEquals(5, fonte.read(buf, 3, 5))
            assertEquals(11, fonte.read(buf, 8, buf.size - 8))
            repeat(16) { assertEquals(((1000 + it) % 251).toByte(), buf[it + 3]) }
            assertEquals(42.toByte(), buf[19])
            repeat(2) { assertEquals(C.RESULT_END_OF_INPUT, fonte.read(buf, 0, buf.size)) }
            assertEquals(0, fonte.read(buf, 0, 0))
        } finally { fonte.close() }
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun buracoDe16BytesNaoConsomeFaixaSeguinteQuandoServidorIgnoraRange() {
        val lidos = AtomicLong()
        lerBuracoDeCache { ConexaoSemRange(it, 100000, lidos) }
        assertEquals(1016L, lidos.get()) // pula o offset uma vez, le apenas a janela
    }

    @Test fun buracoDe16BytesPreservaLimiteEm206ComCorpoMaior() {
        val corpo = ByteArrayInputStream(ByteArray(32768) { ((1000 + it) % 251).toByte() })
        lerBuracoDeCache { url ->
            object : ConexaoFaixa(url, 100000) {
                override fun getInputStream() = corpo
            }
        }
        assertEquals(32768 - 16, corpo.available())
    }

    @Test fun buracoDe16BytesReabertoComo200AposSonda206PulaOffsetUmaVez() {
        val lidos = AtomicLong()
        val aberturas = AtomicInteger()
        lerBuracoDeCache { url ->
            if (aberturas.incrementAndGet() == 1) object : ConexaoFaixa(url, 100000) {
                override fun getHeaderField(name: String?) =
                    if (name == "Content-Range") "bytes 1000-1007/100000" else null
                override fun getInputStream(): InputStream = throw AssertionError("sonda descartada nao deve ser lida")
            } else ConexaoSemRange(url, 100000, lidos)
        }
        assertEquals(2, aberturas.get())
        assertEquals(1016L, lidos.get())
    }

    @Test fun conexaoUnica206ComCorpoTruncadoFalhaNoPrimeiroEofPrematuro() {
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFaixa(url, 100000) {
                override fun getInputStream() = ByteArrayInputStream(ByteArray(7))
            }
        })
        try {
            fonte.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://cdn.invalid/v"))
                .setPosition(1000).setLength(16).build())
            val buf = ByteArray(32768)
            assertEquals(7, fonte.read(buf, 0, buf.size))
            fonte.read(buf, 0, buf.size)
            throw AssertionError("EOF antes do fim da faixa nao e fim do arquivo")
        } catch (_: java.io.EOFException) {} finally { fonte.close() }
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun conexaoUnicaSemTamanhoTerminaNoEofDoCorpo() {
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFalsa(url) {
                override fun getInputStream() = ByteArrayInputStream(ByteArray(17) { it.toByte() })
            }
        })
        try {
            assertEquals(C.LENGTH_UNSET.toLong(), fonte.open(
                DataSpec.Builder().setUri(android.net.Uri.parse("https://cdn.invalid/v")).setPosition(5).build()))
            val buf = ByteArray(32768)
            assertEquals(12, fonte.read(buf, 0, buf.size))
            assertEquals(5.toByte(), buf[0])
            assertEquals(C.RESULT_END_OF_INPUT, fonte.read(buf, 0, buf.size))
        } finally { fonte.close() }
    }

    @Test fun janelaMediaMaiorQueASondaServeAJanelaInteira() {
        // 3 MB pedidos: acima da sonda (1 MB), abaixo do limiar do pool. A
        // conexao unica nao pode herdar o teto da sonda e acabar aos 1 MB.
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val janela = 3L shl 20
        val len = fonte.open(DataSpec.Builder()
            .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
            .setPosition(1000L)
            .setLength(janela)
            .build())
        assertEquals(janela, len)
        val buf = ByteArray(1 shl 16)
        var lidos = 0L
        while (true) {
            val n = fonte.read(buf, 0, buf.size)
            if (n == C.RESULT_END_OF_INPUT) break
            lidos += n
        }
        fonte.close()
        assertEquals(janela, lidos)
    }

    @Test fun buracoGrandeNaoBaixaTudoNaSonda() {
        // Seek para tras sobre 200 MB sem cache: a sonda fica em PRIMEIRO, o
        // resto vai pelo pool, nunca um ByteArray de 200 MB na thread de quem abriu.
        val conexoes = java.util.Collections.synchronizedList(ArrayList<ConexaoFaixa>())
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, 24891962527L).also { conexoes += it }
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(0L)
                .setLength(200L shl 20)
                .build())
            assertEquals(200L shl 20, len)
            assertEquals("bytes=0-${(1 shl 20) - 1}", conexoes[0].getRequestProperty("Range"))
        } finally {
            fonte.close()
        }
    }

    @Test fun aberturaComumUsaParalelo() {
        // Abertura progressiva comum (length UNSET, arquivo de 24 GB): tem que
        // criar o pool. A janela e o resto do arquivo, nao o pedaco de sonda.
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        var pool: java.util.concurrent.ExecutorService? = null
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(0L)
                .setLength(C.LENGTH_UNSET.toLong())
                .build())
            assertEquals(24891962527L, len)
            pool = exec.get(fonte) as java.util.concurrent.ExecutorService
            assertTrue("abertura comum deve criar o pool", pool != null)
            val buf = ByteArray(16)
            assertEquals(16, fonte.read(buf, 0, 16))
        } finally {
            fonte.close()
            // Os fios do pool contam +1/-1 em Estat.conexoes: sem espera-los,
            // o saldo vaza para o assert do teste seguinte.
            pool?.let { assertTrue(it.awaitTermination(10, TimeUnit.SECONDS)) }
            assertEquals(0, ParaleloDataSource.Estat.conexoes.get())
        }
    }

    @Test fun fimDoArquivoDivideOIndiceEntreAsConexoes() {
        // Ant-Man (Shield, 16/10/2026): o Media3 abriu os 4 002 478 bytes finais
        // de um arquivo de 50 881 735 023 para ler o indice (Cues). Pela conexao
        // unica, 24 s. Agora: sonda de 1 MB + o resto em pedacos pelo pool, ao
        // mesmo tempo, e os bytes chegam inteiros e em ordem.
        val total = 50881735023L
        val pos = 50877732545L
        val conexoes = java.util.Collections.synchronizedList(ArrayList<ConexaoFaixa>())
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFaixa(url, total) {
                // Cada byte carrega o proprio offset: a ordem e conferivel.
                override fun getInputStream(): InputStream {
                    val r = getRequestProperty("Range")!!.removePrefix("bytes=")
                    val ini = r.substringBefore('-').toLong()
                    val fim = r.substringAfter('-').let { if (it.isEmpty()) total - 1 else it.toLong() }
                    return ByteArrayInputStream(ByteArray((fim - ini + 1).toInt()) { ((ini + it) % 251).toByte() })
                }
            }.also { conexoes += it }
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        var pool: java.util.concurrent.ExecutorService? = null
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(pos)
                .setLength(C.LENGTH_UNSET.toLong())
                .build())
            assertEquals(total - pos, len)
            pool = exec.get(fonte) as java.util.concurrent.ExecutorService?
            assertTrue("o fim do arquivo deve usar o pool", pool != null)
            val buf = ByteArray(1 shl 16)
            var lidos = 0L
            while (true) {
                val n = fonte.read(buf, 0, buf.size)
                if (n == C.RESULT_END_OF_INPUT) break
                for (i in 0 until n) assertEquals(((pos + lidos + i) % 251).toByte(), buf[i])
                lidos += n
            }
            assertEquals(total - pos, lidos)
            val faixas = conexoes.map { it.getRequestProperty("Range") }
            assertEquals("bytes=$pos-${pos + (1 shl 20) - 1}", faixas[0])
            // A sonda fica com 1/4 da janela; o resto vai em 3 pedacos contiguos
            // ate o ultimo byte (a ordem de criacao depende dos fios).
            assertEquals(4, faixas.size)
            val pedacos = faixas.drop(1).map { f ->
                val r = f!!.removePrefix("bytes=")
                r.substringBefore('-').toLong() to r.substringAfter('-').toLong()
            }.sortedBy { it.first }
            assertEquals(pos + (total - pos + 3) / 4, pedacos.first().first)
            assertEquals(total - 1, pedacos.last().second)
            for (i in 1 until pedacos.size) assertEquals(pedacos[i - 1].second + 1, pedacos[i].first)
        } finally {
            fonte.close()
            pool?.let { assertTrue(it.awaitTermination(10, TimeUnit.SECONDS)) }
            assertEquals(0, ParaleloDataSource.Estat.conexoes.get())
        }
    }

    // Le a janela inteira e devolve os Ranges pedidos.
    private fun lerFim(total: Long, janela: Long): Pair<List<String>, Boolean> {
        val conexoes = java.util.Collections.synchronizedList(ArrayList<ConexaoFaixa>())
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            ConexaoFaixa(url, total).also { conexoes += it }
        }, dormir = { throw AssertionError("conexao viva nao deve esperar retry") })
        val exec = ParaleloDataSource::class.java.getDeclaredField("exec")
        exec.isAccessible = true
        var pool: java.util.concurrent.ExecutorService? = null
        try {
            val len = fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
                .setPosition(total - janela)
                .setLength(C.LENGTH_UNSET.toLong())
                .build())
            assertEquals(janela, len)
            pool = exec.get(fonte) as java.util.concurrent.ExecutorService?
            val buf = ByteArray(1 shl 16)
            var lidos = 0L
            while (true) {
                val n = fonte.read(buf, 0, buf.size)
                if (n == C.RESULT_END_OF_INPUT) break
                lidos += n
            }
            assertEquals(janela, lidos)
        } finally {
            fonte.close()
            pool?.let { assertTrue(it.awaitTermination(10, TimeUnit.SECONDS)) }
        }
        return conexoes.map { it.getRequestProperty("Range")!! } to (pool != null)
    }

    @Test fun indiceMenorQueASondaTambemSeDivide() {
        // Outro remux (Shield, 17/10/2026): 612 132 bytes finais, 5,3 s pela
        // conexao unica. A sonda ja cobria a janela; agora fica com 1/4 dela.
        val (faixas, pool) = lerFim(54212259960L, 612132L)
        assertTrue(pool)
        assertEquals(4, faixas.size)
    }

    @Test fun fimDoArquivoMinusculoSegueNaConexaoUnica() {
        // 200 KB finais: menos de dois pedacos minimos, nada de pool.
        val (faixas, pool) = lerFim(24891962527L, 200L shl 10)
        assertFalse(pool)
        assertEquals(1, faixas.size)   // o Content-Range da sonda cobre o indice inteiro
    }

    // Link do addon que redireciona (307) para o CDN do debrid; o host em
    // `vencido` responde 403 (link vencido).
    private class Rede(val total: Long) {
        val noAddon = AtomicInteger()
        val noCdn = AtomicInteger()
        @Volatile var cdn = "https://cdn1.invalid/f?token=a"
        @Volatile var vencido = ""
        @Volatile var offsetErrado = ""
        // Host que responde 200 com um "clipe de erro" de 5000 bytes.
        @Volatile var clipe = ""
        fun conexao(url: URL): HttpURLConnection =
            if (url.host == "addon.invalid") {
                noAddon.incrementAndGet()
                val destino = cdn
                object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = 307
                    override fun getHeaderField(name: String?): String? =
                        if (name == "Location") destino else null
                }
            } else {
                noCdn.incrementAndGet()
                val recusa = url.host == vencido
                if (url.host == clipe) object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = HTTP_OK
                    override fun getContentLengthLong(): Long = 5000
                    override fun getInputStream(): InputStream = ByteArrayInputStream(ByteArray(5000))
                    override fun getHeaderField(name: String?): String? = null
                } else object : ConexaoFaixa(url, total) {
                    override fun getResponseCode(): Int = if (recusa) HTTP_FORBIDDEN else super.getResponseCode()
                    override fun getHeaderField(name: String?): String? =
                        if (name == "Content-Range" && url.host == offsetErrado) "bytes 0-1/$total"
                        else super.getHeaderField(name)
                }
            }
    }

    private fun abrirDois(fonte: ParaleloDataSource, pos: Long) {
        try {
            fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://addon.invalid/play/abc"))
                .setPosition(pos).setLength(2L).build())
        } finally { fonte.close() }
    }

    @Test fun cabecalhoChegaSemLerUmMegabyteNemDispararOProximoPedido() {
        val lidos = AtomicInteger()
        val aberturas = AtomicInteger()
        val total = 50L shl 20
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            aberturas.incrementAndGet()
            object : ConexaoFaixa(url, total) {
                override fun getInputStream() = object : ByteArrayInputStream(ByteArray(1 shl 20)) {
                    override fun read(dest: ByteArray, off: Int, len: Int): Int =
                        super.read(dest, off, len).also { if (it > 0) lidos.addAndGet(it) }
                }
            }
        })
        try {
            assertEquals(total, fonte.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://cdn.invalid/v")).build()))
            assertEquals(0, lidos.get())
            assertEquals(16, fonte.read(ByteArray(16), 0, 16))
            assertEquals(16, lidos.get())
            // Como no seek para o Cues: encerra logo depois do cabecalho.
        } finally { fonte.close() }
        assertEquals(1, aberturas.get())
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun sondaEPoolEntregamCadaByteUmaVezMesmoComOffsetELeiturasDesalinhadas() {
        fun byteEm(i: Long): Byte = (i xor (i shr 13) xor (i shr 22)).toByte()
        val pos = 1007L
        val janela = (9L shl 20) + 13
        val total = 50L shl 20
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFaixa(url, total) {
                override fun getInputStream(): InputStream {
                    val ini = getRequestProperty("Range")!!.substringAfter('=').substringBefore('-').toLong()
                    return ByteArrayInputStream(ByteArray(contentLengthLong.toInt()) { byteEm(ini + it) })
                }
            }
        })
        try {
            val pedido = DataSpec.Builder().setUri(android.net.Uri.parse("https://cdn.invalid/v"))
                .setPosition(pos).setLength(janela).build()
            assertEquals(janela, fonte.open(pedido))
            val buf = ByteArray(65537)
            var lidos = 0L
            while (true) {
                val n = fonte.read(buf, 4, buf.size - 4)
                if (n == C.RESULT_END_OF_INPUT) break
                assertTrue(n > 0)
                for (i in 0 until n) if (buf[i + 4] != byteEm(pos + lidos + i))
                    throw AssertionError("descontinuidade no byte ${pos + lidos + i}")
                lidos += n
            }
            assertEquals(janela, lidos)
        } finally { fonte.close() }
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun soPublicaAOrigemFinalSemCredenciaisNemCaminho() {
        val rede = Rede(50L shl 20).apply { cdn = "https://user:secret@CDN.invalid:8443/f?token=a" }
        val origens = ArrayList<String?>()
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = rede::conexao, onOrigin = { origens += it })
        try {
            fonte.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://addon.invalid/play/abc")).build())
            assertEquals(listOf("https://cdn.invalid:8443"), origens)
        } finally { fonte.close() }
    }

    @Test fun novaOrigemAposASondaInvalidaPartidaUmaVezMesmoComVariosWorkers() {
        val total = 10L shl 20
        val primeira = AtomicBoolean(true)
        val origens = java.util.Collections.synchronizedList(ArrayList<String?>())
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            if (primeira.getAndSet(false) || url.host == "segundo.invalid") ConexaoFaixa(url, total)
            else object : ConexaoFalsa(url) {
                override fun getResponseCode() = 307
                override fun getHeaderField(name: String?) =
                    if (name == "Location") "https://segundo.invalid/video?ticket=privado" else null
            }
        }, onOrigin = { origens.add(it) })
        try {
            fonte.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://primeiro.invalid/video")).build())
            val buffer = ByteArray(131072)
            while (fonte.read(buffer, 0, buffer.size) > 0) {}
            assertEquals(listOf("https://primeiro.invalid", null), origens)
        } finally { fonte.close() }
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun sondaComOffsetErradoFalhaAntesDePublicarOrigem() {
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFaixa(url, 50000000L) {
                override fun getHeaderField(name: String?): String? =
                    if (name == "Content-Range") "bytes 1-1048575/50000000" else null
            }
        }, onOrigin = { throw AssertionError("nao publicar origem de faixa invalida") })
        try {
            fonte.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://cdn.invalid/v")).build())
            throw AssertionError("offset incorreto foi aceito")
        } catch (_: IOException) {} finally { fonte.close() }
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun corpoDaSondaTruncadoNaoViraFimDoVideo() {
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            object : ConexaoFaixa(url, 50L shl 20) {
                override fun getInputStream(): InputStream = ByteArrayInputStream(ByteArray(10))
            }
        })
        try {
            fonte.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://cdn.invalid/v")).build())
            assertEquals(10, fonte.read(ByteArray(20), 0, 20))
            fonte.read(ByteArray(20), 0, 20)
            throw AssertionError("truncamento da sonda ignorado")
        } catch (_: java.io.EOFException) {} finally { fonte.close() }
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun sondaEncurtadaPeloServidorNaoPulaBytes() {
        val fimSonda = 65536L
        val total = 10L shl 20
        val primeiro = AtomicBoolean(true)
        val inicioPool = AtomicLong(Long.MAX_VALUE)
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            if (primeiro.getAndSet(false)) object : ConexaoFaixa(url, total) {
                override fun getHeaderField(name: String?): String? =
                    if (name == "Content-Range") "bytes 0-${fimSonda - 1}/$total" else null
                override fun getInputStream(): InputStream = ByteArrayInputStream(ByteArray(fimSonda.toInt()))
            } else object : ConexaoFaixa(url, total) {
                override fun getInputStream(): InputStream {
                    val ini = getRequestProperty("Range")!!.substringAfter('=').substringBefore('-').toLong()
                    inicioPool.accumulateAndGet(ini, ::minOf)
                    return super.getInputStream()
                }
            }
        })
        try {
            fonte.open(DataSpec.Builder().setUri(android.net.Uri.parse("https://cdn.invalid/v")).build())
            val buf = ByteArray(131072)
            var lidos = 0L
            while (true) {
                val n = fonte.read(buf, 0, buf.size)
                if (n == C.RESULT_END_OF_INPUT) break
                lidos += n
            }
            assertEquals(fimSonda, inicioPool.get())
            assertEquals(total, lidos)
        } finally { fonte.close() }
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun janelaAceleraNoPrimeiroAtrasoESoAliviaComFolgaConfirmada() {
        val janela = JanelaProgressiva(100, "exemplo.invalid")
        assertEquals(4, janela.capacidade)
        assertEquals(4, janela.pedidos)
        repeat(4) { janela.consumir(pronto = true, folga = false) }
        assertEquals(4, janela.pedidos)
        repeat(2) { janela.consumir(pronto = true, folga = true) }
        assertEquals(4, janela.pedidos)
        janela.consumir(pronto = true, folga = true)
        assertEquals(2, janela.pedidos)
        janela.consumir(pronto = false, folga = true)
        assertEquals(8, janela.pedidos)
        janela.consumir(pronto = true, folga = false)
        assertEquals(4, janela.pedidos)
        assertEquals(3, JanelaProgressiva(4, "cdn.TB-CDN.st").capacidade)
        assertEquals(1, JanelaProgressiva(1, "cdn.TB-CDN.st").capacidade)
    }

    @Test fun aberturaSeguinteVaiDiretoAoDestinoDoAddon() {
        val rede = Rede(24891962527L)
        val destinos = DestinosAddon(agora = { 1000L })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        assertEquals(1, rede.noAddon.get())
        // Indice no fim, volta ao inicio, seek: nenhuma passa de novo pelo addon.
        abrirDois(nova(), 24891962000L)
        abrirDois(nova(), 5000L)
        assertEquals(1, rede.noAddon.get())
        assertEquals(3, rede.noCdn.get())
    }

    @Test fun destinoRecusadoVoltaAoAddonEGuardaONovo() {
        val rede = Rede(24891962527L)
        val destinos = DestinosAddon(agora = { 1000L })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        // O link do CDN venceu: 403 no destino guardado, o addon da um novo.
        rede.vencido = "cdn1.invalid"
        rede.cdn = "https://cdn2.invalid/f?token=b"
        val cdnAntes = rede.noCdn.get()
        abrirDois(nova(), 7000L)
        assertEquals(2, rede.noAddon.get())
        assertEquals(cdnAntes + 2, rede.noCdn.get())   // cdn1 recusou, cdn2 serviu
        assertEquals("cdn2.invalid", destinos.buscar("https://addon.invalid/play/abc")?.host)
        // E a abertura seguinte ja vai direto ao cdn2.
        abrirDois(nova(), 9000L)
        assertEquals(2, rede.noAddon.get())
    }

    @Test fun destinoQueServeOutroArquivoVoltaAoAddon() {
        // O CDN vencido responde 200 com um clipe de erro de 5000 bytes em vez
        // de 403: o tamanho nao bate com o do arquivo, entao nao e ele.
        val rede = Rede(24891962527L)
        val destinos = DestinosAddon(agora = { 1000L })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        assertEquals(24891962527L, destinos.tamanhoDe("https://addon.invalid/play/abc"))
        rede.clipe = "cdn1.invalid"
        rede.cdn = "https://cdn2.invalid/f?token=b"
        val fonte = nova()
        val len = try {
            fonte.open(DataSpec.Builder()
                .setUri(android.net.Uri.parse("https://addon.invalid/play/abc"))
                .setPosition(7000L).setLength(2L).build())
        } finally { fonte.close() }
        assertEquals(2L, len)
        assertEquals(2, rede.noAddon.get())
        assertEquals("cdn2.invalid", destinos.buscar("https://addon.invalid/play/abc")?.host)
    }

    @Test fun mesmoTamanhoComOffsetErradoNuncaFicaGuardadoEVoltaAoAddon() {
        for (jaGuardado in listOf(false, true)) {
            val chave = "https://addon.invalid/play/abc"
            val rede = Rede(50L shl 20)
            val destinos = DestinosAddon(agora = { 1000L })
            if (jaGuardado) abrirDois(ParaleloDataSource(null, emptyMap(), destinos = destinos,
                novaConexao = rede::conexao), 0L)
            rede.offsetErrado = "cdn1.invalid"
            val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos,
                novaConexao = { url ->
                    // A factory roda com a vaga atual reservada, antes de
                    // registrar a conexao. Nenhuma tentativa anterior ficou.
                    assertEquals(MediaHttpBudget.LIMIT - 1, MediaHttpBudget.available())
                    if (url.host == "addon.invalid") assertEquals(null, destinos.buscar(chave))
                    rede.conexao(url).also {
                        if (url.host == "cdn1.invalid") rede.cdn = "https://cdn2.invalid/f?token=b"
                    }
                }, dormir = { throw AssertionError("primeira volta deve ser imediata") }) }
            abrirDois(nova(), 7000L)
            assertEquals("cdn2.invalid", destinos.buscar(chave)?.host)
            abrirDois(nova(), 9000L)
            assertEquals(2, rede.noAddon.get())
            assertEquals(if (jaGuardado) 4 else 3, rede.noCdn.get())
            assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
        }
    }

    @Test fun redirecionamentoSempreComOffsetErradoRespeitaTresTentativas() {
        val rede = Rede(50L shl 20).apply { offsetErrado = "cdn1.invalid" }
        val destinos = DestinosAddon(agora = { 1000L })
        try {
            abrirDois(ParaleloDataSource(null, emptyMap(), destinos = destinos,
                novaConexao = rede::conexao, dormir = {}), 7000L)
            throw AssertionError("faixa invalida aceita")
        } catch (_: FalhaDownloadParalelo) {}
        assertEquals(3, rede.noAddon.get())
        assertEquals(3, rede.noCdn.get())
        assertEquals(null, destinos.buscar("https://addon.invalid/play/abc"))
        assertEquals(MediaHttpBudget.LIMIT, MediaHttpBudget.available())
    }

    @Test fun destinoVencidoNaoEReusado() {
        val rede = Rede(24891962527L)
        var agora = 0L
        val destinos = DestinosAddon(agora = { agora })
        val nova = { ParaleloDataSource(null, emptyMap(), destinos = destinos, novaConexao = rede::conexao,
            dormir = { throw AssertionError("nao deve esperar retry") }) }
        abrirDois(nova(), 0L)
        agora = DestinosAddon.VALIDADE_MS
        abrirDois(nova(), 0L)
        assertEquals(2, rede.noAddon.get())
    }

    private val link = "https://addon.invalid/play/abc"
    private fun fonte(rede: Rede, destinos: DestinosAddon) = ParaleloDataSource(null, emptyMap(), destinos = destinos,
        novaConexao = rede::conexao, dormir = { throw AssertionError("nao deve esperar retry") })

    @Test fun aSessaoSeguinteDaMesmaUrlVaiDiretoAoDestino() {
        val rede = Rede(24891962527L)
        val ultimo = UltimoDestino { 1000L }
        val primeira = ultimo.daSessao(link, "A: 1", 7L)
        abrirDois(fonte(rede, primeira), 0L)
        ultimo.guardar(link, "A: 1", 7L, primeira)
        abrirDois(fonte(rede, ultimo.daSessao(link, "A: 1", 7L)), 0L)
        assertEquals(1, rede.noAddon.get())
        assertEquals(2, rede.noCdn.get())
        // Outra rede, outros cabecalhos ou outra URL passam pelo addon.
        assertEquals(null, ultimo.daSessao(link, "A: 1", 8L).buscar(link))
        assertEquals(null, ultimo.daSessao(link, "A: 1", 0L).buscar(link))
        assertEquals(null, ultimo.daSessao(link, "A: 2", 7L).buscar(link))
        assertEquals(null, ultimo.daSessao("$link/2", "A: 1", 7L).buscar("$link/2"))
        ultimo.esquecer()
        assertEquals(null, ultimo.daSessao(link, "A: 1", 7L).buscar(link))
    }

    @Test fun destinoHerdadoQueRecusaAceitaOutroArquivoDoAddon() {
        val rede = Rede(24891962527L)
        val ultimo = UltimoDestino { 1000L }
        val primeira = ultimo.daSessao(link, "", 7L)
        abrirDois(fonte(rede, primeira), 0L)
        ultimo.guardar(link, "", 7L, primeira)
        // Entre as duas sessoes o addon passou a servir outro arquivo.
        val outra = Rede(9L shl 30).apply { vencido = "cdn1.invalid"; cdn = "https://cdn2.invalid/f?token=b" }
        val segunda = ultimo.daSessao(link, "", 7L)
        abrirDois(fonte(outra, segunda), 0L)
        assertEquals(1, outra.noAddon.get())
        assertEquals(9L shl 30, segunda.tamanhoDe(link))
        // Dentro da sessao o tamanho volta a valer como identidade.
        outra.clipe = "cdn2.invalid"; outra.cdn = "https://cdn3.invalid/f?token=c"
        abrirDois(fonte(outra, segunda), 5000L)
        assertEquals(2, outra.noAddon.get())
        assertEquals("cdn3.invalid", segunda.buscar(link)?.host)
    }

    @Test fun fonteLargadaPeloCNaoRepeteONoDoCdn() {
        val rede = Rede(24891962527L)
        val ultimo = UltimoDestino { 1000L }
        val primeira = ultimo.daSessao(link, "A: 1", 7L)
        abrirDois(fonte(rede, primeira), 0L)
        ultimo.guardar(link, "A: 1", 7L, primeira)
        ultimo.largar("$link/outra")
        assertEquals("cdn1.invalid", ultimo.daSessao(link, "A: 1", 7L).buscar(link)?.host)
        // Prazo, travada ou troca: a mesma URL volta ao addon.
        ultimo.largar(link)
        assertEquals(null, ultimo.daSessao(link, "A: 1", 7L).buscar(link))
        // O "pronto" atrasado da sessao largada nao guarda o no outra vez.
        ultimo.guardar(link, "A: 1", 7L, primeira)
        assertEquals(null, ultimo.daSessao(link, "A: 1", 7L).buscar(link))
        // A sessao nova, que pediu o caminho ao addon, volta a valer.
        val nova = ultimo.daSessao(link, "A: 1", 7L)
        abrirDois(fonte(rede, nova), 0L)
        ultimo.guardar(link, "A: 1", 7L, nova)
        assertEquals("cdn1.invalid", ultimo.daSessao(link, "A: 1", 7L).buscar(link)?.host)
    }

    @Test fun destinoSoConferidoValeUmaAbertura() {
        val rede = Rede(24891962527L)
        val ultimo = UltimoDestino { 1000L }
        ultimo.conferido(link, "", 7L, rede.cdn)
        abrirDois(fonte(rede, ultimo.daSessao(link, "", 7L)), 0L)
        assertEquals(0, rede.noAddon.get())
        abrirDois(fonte(rede, ultimo.daSessao(link, "", 7L)), 0L)
        assertEquals(1, rede.noAddon.get())
        ultimo.conferido(link, "", 7L, "ftp://cdn1.invalid/f")
        ultimo.conferido(link, "", 0L, rede.cdn)
        assertEquals(null, ultimo.daSessao(link, "", 7L).buscar(link))
    }

    @Test fun semRedirecionamentoNadaEGuardado() {
        val destinos = DestinosAddon(agora = { 0L })
        destinos.lembrar("https://cdn.invalid/f", URL("https://cdn.invalid/f"))
        assertEquals(null, destinos.buscar("https://cdn.invalid/f"))
    }

    @Test fun janelaVaziaAbreSemConectar() {
        // DataSpec de 0 byte: abre vazio, sem Range invalido (pos-1) nem 416.
        val aberturas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(), novaConexao = { url ->
            aberturas.incrementAndGet()
            ConexaoFaixa(url, 24891962527L)
        }, dormir = { throw AssertionError("janela vazia nao deve esperar retry") })
        val len = fonte.open(DataSpec.Builder()
            .setUri(android.net.Uri.parse("https://example.invalid/video.mkv"))
            .setPosition(613230448L)
            .setLength(1L)
            .build().also { d ->
                // O Builder do media3 recusa length=0, mas o campo e public: abrir()
                // tem que abrir vazio em vez de pedir o Range invalido (pos-1).
                val campo = DataSpec::class.java.getDeclaredField("length")
                campo.isAccessible = true
                campo.set(d, 0L)
            })
        assertEquals(0L, len)
        assertEquals(0, aberturas.get())
        assertEquals(C.RESULT_END_OF_INPUT.toLong(), fonte.read(ByteArray(2), 0, 2).toLong())
        fonte.close()
    }

    @Test fun aberturaInicialRepeteSemEsperarNaPrimeiraFalha() {
        val aberturas = AtomicInteger()
        val esperas = ArrayList<Long>()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { url ->
                val tentativa = aberturas.incrementAndGet()
                if (tentativa == 1) object : ConexaoFalsa(url) {
                    override fun getResponseCode(): Int = throw IOException("sem rota")
                } else ConexaoFalsa(url)
            },
            dormir = { esperas += it })
        fonte.conectarComRetry(URL("https://example.invalid/video.mkv"), 0, 1023, 0L)
        fonte.close()
        assertEquals(2, aberturas.get())
        assertEquals(emptyList<Long>(), esperas)
    }

    @Test fun closeDesconectaAberturaEmVoo() {
        val entrou = CountDownLatch(1)
        val saiu = CountDownLatch(1)
        val conexao = object : ConexaoFalsa(URL("https://example.invalid/video.mkv")) {
            override fun getResponseCode(): Int {
                entrou.countDown()
                while (!desconectou.get()) Thread.sleep(5)
                throw IOException("desconectada")
            }
        }
        val aberturas = AtomicInteger()
        val fonte = ParaleloDataSource(null, emptyMap(),
            novaConexao = { aberturas.incrementAndGet(); conexao },
            dormir = { throw AssertionError("cancelamento nao deve repetir") })
        val erro = AtomicReference<IOException?>()
        val t = Thread {
            try { fonte.conectarComRetry(conexao.url, 0, 1023) }
            catch (e: IOException) { erro.set(e) }
            finally { saiu.countDown() }
        }
        t.start()
        assertTrue(entrou.await(2, TimeUnit.SECONDS))

        fonte.close()

        assertTrue(saiu.await(2, TimeUnit.SECONDS))
        assertTrue(conexao.desconectou.get())
        assertEquals(1, aberturas.get())
        assertTrue("close deve sair como InterruptedIOException, recebeu ${erro.get()}", erro.get() is InterruptedIOException)
        // O finally libera `saiu` imediatamente antes de Thread.run retornar.
        t.join(200)
        assertFalse(t.isAlive)
    }
}
