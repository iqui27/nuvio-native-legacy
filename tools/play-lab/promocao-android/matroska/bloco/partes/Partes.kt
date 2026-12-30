package space.nuvio.nativelegacy

import androidx.media3.datasource.DataSpec
import java.io.IOException
import java.net.HttpURLConnection
import java.security.MessageDigest
import java.util.concurrent.TimeUnit
import java.util.concurrent.TimeoutException

internal class Incompativel : IOException("resposta incompatível com a abertura do ensaio")

/** Uma instância por DestinosAddon. O ensaio só ativa em abertura direta de arquivo. */
internal class SessaoDePartes {
    private var iniciou = false
    private var confirmada: Identidade? = null

    @Synchronized fun antes(s: DataSpec, simples: Boolean): Identidade? =
        confirmada?.also { it.confirmar(simples && elegivel(s) && it.mesmoPedido(s)) }

    @Synchronized fun depois(s: DataSpec, simples: Boolean, c: HttpURLConnection,
                             total: Long, fim: Long): Identidade? {
        if (!iniciou) {
            iniciou = true
            if (simples && elegivel(s) && s.position == 0L)
                confirmada = Identidade.iniciar(s, c, total, fim)
        }
        return confirmada?.also {
            it.confirmar(simples && elegivel(s) && it.mesmoPedido(s))
            it.validar(c, total, fim - s.position)
        }
    }

    private fun elegivel(s: DataSpec) = s.length == -1L && s.httpMethod == DataSpec.HTTP_METHOD_GET &&
        s.uriPositionOffset == 0L && s.httpBody == null && s.key == null && s.customData == null &&
        s.flags == 6 && s.httpRequestHeaders == mapOf("Icy-MetaData" to "1")
}

internal class Identidade private constructor(
    private val alvo: ByteArray, private val etag: ByteArray, private val tamanho: Long
) {
    @Volatile private var invalidada = false
    companion object {
        private fun resumo(s: String) = MessageDigest.getInstance("SHA-256").digest(s.toByteArray())

        private fun HttpURLConnection.valores(nome: String) =
            headerFields.filterKeys { it != null && it.equals(nome, true) }.values.flatten()

        private fun forte(c: HttpURLConnection, n: Long): String? {
            val tamanho = c.valores("Content-Length").singleOrNull() ?: return null
            if (c.responseCode != 206 || n <= 0L || c.valores("Content-Range").size != 1 ||
                tamanho.any { it !in '0'..'9' } || tamanho.toLongOrNull() != n ||
                c.valores("Transfer-Encoding").isNotEmpty() ||
                c.valores("Content-Encoding").any { !it.equals("identity", true) } ||
                c.valores("icy-metaint").isNotEmpty() ||
                c.valores("Content-Type").any { it.trim().startsWith("multipart/", true) }) return null
            val e = c.valores("ETag").singleOrNull() ?: return null
            if (e.length !in 3..512 || e.first() != '"' || e.last() != '"' ||
                e.substring(1, e.length-1).any { it.code !in 0x21..0x7e || it == '"' }) return null
            return e
        }

        fun iniciar(s: DataSpec, c: HttpURLConnection, total: Long, fim: Long): Identidade? {
            if (total <= 0L || c.url.toExternalForm() != s.uri.toString()) return null
            val e = forte(c, fim - s.position) ?: return null
            return Identidade(resumo(s.uri.toString()), resumo(e), total)
        }
    }

    fun mesmoPedido(s: DataSpec) = alvo.contentEquals(resumo(s.uri.toString()))

    fun confirmar(ok: Boolean = true) {
        if (!ok) invalidada = true
        if (invalidada) throw Incompativel()
    }

    fun conferirTag(c: HttpURLConnection) {
        val e = c.valores("ETag").singleOrNull()
        confirmar(e != null && etag.contentEquals(resumo(e)))
    }

    // O leitor já validou início, fim inclusivo e total em fimDaFaixa.
    fun validar(c: HttpURLConnection, total: Long, n: Long) {
        val e = forte(c, n)
        confirmar(total == tamanho && alvo.contentEquals(resumo(c.url.toExternalForm())) &&
            e != null && etag.contentEquals(resumo(e)))
    }
}

/**
 * Um produtor escreve estritamente depois de publicado. Só o consumidor copia
 * o prefixo, dentro do mesmo monitor em que o produtor avança a fronteira.
 * O Future continua responsável pela conclusão, falha, timeout e cancelamento.
 */
internal class Parte(val inicio: Long, private val tamanho: Int) {
    private val trava = Object()
    private var dados: ByteArray? = null
    private var publicado = 0
    private var terminou = false

    fun anexar(a: ByteArray) = synchronized(trava) {
        if (a.size != tamanho || publicado > 0 || terminou) throw Incompativel()
        dados = a
    }

    fun publicou() = synchronized(trava) { publicado > 0 }

    fun avancar(n: Int) = synchronized(trava) {
        if (terminou || dados == null || n <= 0 || n > tamanho - publicado) throw Incompativel()
        publicado += n
        trava.notifyAll()
    }

    fun concluir() = synchronized(trava) {
        terminou = true
        dados = null
        trava.notifyAll()
    }

    fun copiar(pos: Long, destino: ByteArray, offset: Int, n: Int, limite: Long): Int =
        synchronized(trava) {
            if (pos < inicio || pos - inicio >= tamanho) throw Incompativel()
            val de = (pos - inicio).toInt()
            while (!terminou && de >= publicado) {
                val restante = limite - System.nanoTime()
                if (restante <= 0L) throw TimeoutException()
                PontosDeTeste.esperando(pos)
                TimeUnit.NANOSECONDS.timedWait(trava, restante)
            }
            // Nunca liberar o último byte antes do Future confirmar o corpo.
            if (terminou || publicado == tamanho) return@synchronized 0
            val qtd = minOf(n, publicado - de)
            System.arraycopy(dados!!, de, destino, offset, qtd)
            qtd
        }
}
