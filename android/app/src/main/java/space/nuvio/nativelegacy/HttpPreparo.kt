package space.nuvio.nativelegacy

import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.HttpDataSource
import java.io.InterruptedIOException

/** Só envolve a origem HTTP, por baixo do cache. A reserva cobre inclusive
 * os redirecionamentos internos do DefaultHttpDataSource até o close real. */
internal class HttpPreparo(
    private val http: DataSource.Factory,
    private val tentar: () -> AutoCloseable?,
    private val semVaga: () -> Unit,
) : DataSource.Factory {
    private var adotado = false
    private var recusado = false

    // O Play pode alcançar a fila do próximo episódio antes da notificação
    // de recusa do leitor. Nesse caso a abertura normal assume imediatamente.
    @Synchronized fun adotar(): Boolean {
        if (recusado) return false
        adotado = true
        return true
    }

    private fun reservar(): AutoCloseable? {
        synchronized(this) {
            if (adotado) return null
            if (recusado) throw InterruptedIOException("preload canceled")
            tentar()?.let { return it }
            recusado = true
        }
        semVaga()
        throw InterruptedIOException("preload busy")
    }

    // O método padrão getResponseHeaders() de DataSource não é delegado
    // pelo Kotlin. Confira os dados na resposta real sem expor cabeçalhos.
    interface Resposta {
        fun totalConfirmado(s: DataSpec, disponivel: Long): Long
    }

    private fun total(http: HttpDataSource, s: DataSpec, disponivel: Long): Long {
        if (disponivel <= 0L || disponivel > Long.MAX_VALUE - s.position) return -1L
        val uri = http.uri ?: return -1L
        if (!uri.scheme.equals(s.uri.scheme, true) || !uri.host.equals(s.uri.host, true) ||
            uri.port != s.uri.port) return -1L
        val campos = http.responseHeaders
        fun campo(nome: String) = campos.entries.firstOrNull { it.key.equals(nome, true) }?.value
        if (campo("Content-Length")?.singleOrNull()?.toLongOrNull() != disponivel ||
            campo("Transfer-Encoding") != null) return -1L
        val codificacao = campo("Content-Encoding")
        if (codificacao != null && !codificacao.singleOrNull().equals("identity", true)) return -1L
        val faixas = campo("Content-Range")
        if (http.responseCode == 200) {
            // Sem Range no pedido, 200 só vale para o recurso inteiro. Evite
            // guardar o tamanho de um aviso do provedor ou de um corpo sem seek.
            val tipo = campo("Content-Type")?.singleOrNull()?.substringBefore(';')?.trim().orEmpty()
            if (s.position != 0L || s.length >= 0L || faixas != null ||
                !campo("Accept-Ranges")?.singleOrNull().equals("bytes", true) ||
                !(tipo.startsWith("video/", true) || tipo.equals("application/octet-stream", true))) return -1L
            return disponivel
        }
        if (http.responseCode != 206) return -1L
        val faixa = faixas?.singleOrNull()?.trim() ?: return -1L
        val fim = s.position + disponivel
        val total = faixa.substringAfterLast('/').toLongOrNull() ?: return -1L
        if (total < fim || s.length < 0L && total != fim ||
            !faixa.equals("bytes ${s.position}-${fim - 1}/$total", true)) return -1L
        return total
    }

    override fun createDataSource(): DataSource {
        val origem = http.createDataSource()
        return object : DataSource by origem, Resposta {
            private var vaga: AutoCloseable? = null
            private var aberta = false

            override fun totalConfirmado(s: DataSpec, disponivel: Long): Long =
                if (vaga != null && origem is HttpDataSource) total(origem, s, disponivel) else -1L

            override fun open(dataSpec: DataSpec): Long {
                check(!aberta)
                vaga = reservar()
                aberta = true
                try {
                    return origem.open(dataSpec)
                } catch (erro: Throwable) {
                    try { close() } catch (e: Exception) { erro.addSuppressed(e) }
                    throw erro
                }
            }

            override fun close() {
                if (!aberta) return
                aberta = false
                try { origem.close() } finally {
                    vaga?.close()
                    vaga = null
                }
            }
        }
    }
}
