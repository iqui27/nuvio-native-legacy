package space.nuvio.nativelegacy

import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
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

    override fun createDataSource(): DataSource {
        val origem = http.createDataSource()
        return object : DataSource by origem {
            private var vaga: AutoCloseable? = null
            private var aberta = false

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
