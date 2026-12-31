package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.HttpDataSource
import androidx.media3.extractor.metadata.icy.IcyHeaders
import java.io.InterruptedIOException

/** Só envolve a origem HTTP, por baixo do cache. A reserva cobre inclusive
 * os redirecionamentos internos do DefaultHttpDataSource até o close real. */
internal class HttpPreparo(
    private val http: DataSource.Factory,
    /** O argumento diz se é mais um leitor do preparo que já tem vaga. */
    private val tentar: (Boolean) -> AutoCloseable?,
    private val semVaga: () -> Unit,
    /** Com um vídeo tocando a segunda vaga faria falta a ele: esperar o
     * primeiro leitor fechar. */
    private val doisLeitores: Boolean = true,
) : DataSource.Factory {
    private val trava = Object()
    private var adotado = false
    private var recusado = false
    private var abertas = 0

    // O Play pode alcançar a fila do próximo episódio antes da notificação
    // de recusa do leitor. Nesse caso a abertura normal assume imediatamente.
    fun adotar(): Boolean = synchronized(trava) {
        if (!recusado) { adotado = true; trava.notifyAll() }
        !recusado
    }

    // DASH e HLS com áudio separado abrem dois leitores ao mesmo tempo. O
    // segundo cobra outra vaga, se puder, ou espera o primeiro fechar. Só a falta da
    // primeira vaga cancela o preparo. A espera acaba também quando o Play o
    // adota, e o cancelamento do leitor interrompe a thread.
    private fun reservar(): AutoCloseable? {
        synchronized(trava) {
            while (true) {
                if (adotado) return null
                if (recusado) throw InterruptedIOException("preload canceled")
                val outra = abertas > 0
                if (!outra || doisLeitores) tentar(outra)?.let { abertas++; return it }
                if (!outra) break
                try { trava.wait(ESPERA_MS) } catch (e: InterruptedException) {
                    Thread.currentThread().interrupt()
                    throw InterruptedIOException("preload interrupted")
                }
            }
            recusado = true
        }
        semVaga()
        throw InterruptedIOException("preload busy")
    }

    private fun devolver(vaga: AutoCloseable) {
        try { vaga.close() } finally {
            synchronized(trava) { abertas--; trava.notifyAll() }
        }
    }

    // O método padrão getResponseHeaders() de DataSource não é delegado
    // pelo Kotlin. Confira os dados na resposta real sem expor cabeçalhos.
    interface Resposta {
        fun totalConfirmado(s: DataSpec, disponivel: Long, fimAdaptativo: Boolean = false): Long
    }

    companion object {
        private const val ESPERA_MS = 100L
        // ProgressiveMediaPeriod 1.8.0 inclui este pedido até em VOD.
        // Não aceitar cabeçalhos de outros pedidos nem ampliar esta exceção
        // para rádios, faixas, outras extensões ou chaves de cache.
        private fun arquivoMkv(s: DataSpec): Boolean {
            if (s.uriPositionOffset != 0L || s.length != C.LENGTH_UNSET.toLong() || s.key != null ||
                s.httpMethod != DataSpec.HTTP_METHOD_GET || s.httpBody != null || s.customData != null ||
                s.uri.path?.endsWith(".mkv", ignoreCase = true) != true) return false
            val campos = s.httpRequestHeaders
            val flags = DataSpec.FLAG_DONT_CACHE_IF_LENGTH_UNKNOWN or DataSpec.FLAG_ALLOW_CACHE_FRAGMENTATION
            if (campos.isEmpty()) return s.flags == 0 || s.flags == flags
            return s.flags == flags && campos.size == 1 &&
                campos[IcyHeaders.REQUEST_HEADER_ENABLE_METADATA_NAME] == IcyHeaders.REQUEST_HEADER_ENABLE_METADATA_VALUE
        }

        fun pedidoMkv(s: DataSpec, disponivel: Long, length: Int) =
            length == 4 && s.position == 0L && disponivel > 1_048_576L && arquivoMkv(s)

        // Na cauda, o leitor paralelo precisa do tamanho antes de pedir 1 MiB.
        // A única informação repassada é o total do 206 da mesma URL.
        fun fimMkv(s: DataSpec, disponivel: Long) =
            s.position >= 1_048_576L && disponivel in 1L..1_048_576L &&
                s.httpRequestHeaders.isNotEmpty() && arquivoMkv(s)
    }

    private fun total(http: HttpDataSource, s: DataSpec, disponivel: Long, fimAdaptativo: Boolean): Long {
        if (disponivel <= 0L || disponivel > Long.MAX_VALUE - s.position) return -1L
        val uri = http.uri ?: return -1L
        if (!uri.scheme.equals(s.uri.scheme, true) || !uri.host.equals(s.uri.host, true) ||
            uri.port != s.uri.port) return -1L
        val campos = http.responseHeaders
        fun campo(nome: String) = campos.entries.firstOrNull { it.key.equals(nome, true) }?.value
        // A leitura paralela recebe a mídia sem o pedido de metadados ICY.
        // Não misturar representações nem reaproveitar metadados intercalados.
        for ((nome, valores) in campos) {
            if (nome.startsWith("icy-", true)) return -1L
            if (nome.equals("Vary", true)) for (valor in valores) for (item in valor.split(',')) {
                val chave = item.trim()
                if (chave == "*" || chave.equals(IcyHeaders.REQUEST_HEADER_ENABLE_METADATA_NAME, true)) return -1L
            }
        }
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
                !(tipo.startsWith("video/", true) || tipo.equals("application/octet-stream", true) ||
                    fimAdaptativo && tipo.equals("audio/mp4", true))) return -1L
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

            override fun totalConfirmado(s: DataSpec, disponivel: Long, fimAdaptativo: Boolean): Long =
                if (vaga != null && origem is HttpDataSource) total(origem, s, disponivel, fimAdaptativo) else -1L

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
                    val minha = vaga
                    vaga = null
                    if (minha != null) devolver(minha)
                }
            }
        }
    }
}
