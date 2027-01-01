package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.C
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.HttpDataSource
import androidx.media3.extractor.metadata.icy.IcyHeaders
import java.io.IOException
import java.io.InterruptedIOException
import java.net.MalformedURLException
import java.net.SocketTimeoutException
import java.net.URL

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
    /** Destino do link do addon, o mesmo que a reprodução usa ao adotar. O
     * Media3 reabre o arquivo no índice e na volta ao início, e cada
     * abertura repetia o redirecionamento. */
    private val destinos: DestinosAddon? = null,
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

    private fun cancelado(erro: IOException) = Thread.currentThread().isInterrupted ||
        generateSequence<Throwable>(erro) { it.cause }.take(8)
            .any { it is InterruptedIOException && it !is SocketTimeoutException }

    // Tamanho do arquivo inteiro nesta resposta, ou -1. Sem ele não há como
    // reconhecer depois um CDN vencido que responde com outro arquivo.
    private fun tamanho(http: HttpDataSource, s: DataSpec, disponivel: Long): Long = when (http.responseCode) {
        206 -> http.responseHeaders.entries.firstOrNull { it.key.equals("Content-Range", true) }
            ?.value?.singleOrNull()?.substringAfterLast('/')?.trim()?.toLongOrNull() ?: -1L
        200 -> if (s.position == 0L && s.length < 0L && disponivel > 0L) disponivel else -1L
        else -> -1L
    }

    // Vai direto ao destino conhecido. Se ele recusar ou servir outro arquivo,
    // volta uma vez ao link do addon. As duas tentativas usam a mesma vaga, e
    // a primeira conexão fecha antes da segunda.
    private fun abrirNoDestino(http: HttpDataSource, s: DataSpec, destinos: DestinosAddon): Long {
        val chave = s.uri.toString()
        val consulta = destinos.consultar(chave)
        var versao = consulta.versao
        if (consulta.destino != null) {
            try {
                val disponivel = http.open(s.withUri(Uri.parse(consulta.destino.toExternalForm())))
                val total = tamanho(http, s, disponivel)
                if (total > 0L && (consulta.tamanho <= 0L || total == consulta.tamanho)) {
                    destinos.confirmar(chave, URL(http.uri.toString()), total, versao)
                    return disponivel
                }
            } catch (erro: IOException) {
                if (cancelado(erro)) throw erro
            }
            try { http.close() } catch (_: IOException) {}
            versao = destinos.invalidar(chave, consulta)
        }
        val disponivel = http.open(s)
        val total = tamanho(http, s, disponivel)
        val fim = try { URL(http.uri.toString()) } catch (_: MalformedURLException) { null }
        // Um link direto segue sem tamanho aqui: quem o confirma é a adoção,
        // com as conferências de totalConfirmado.
        if (total > 0L && fim != null && !fim.host.equals(s.uri.host, true)) destinos.confirmar(chave, fim, total, versao)
        return disponivel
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
                    val conhecidos = destinos
                    return if (conhecidos != null && origem is HttpDataSource && ParaleloDataSource.serve(dataSpec.uri))
                        abrirNoDestino(origem, dataSpec, conhecidos)
                    else origem.open(dataSpec)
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
