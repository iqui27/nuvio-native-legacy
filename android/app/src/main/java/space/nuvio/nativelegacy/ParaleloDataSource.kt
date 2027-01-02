package space.nuvio.nativelegacy

import android.net.Uri
import android.util.Log
import androidx.media3.common.C
import androidx.media3.common.PlaybackException
import androidx.media3.exoplayer.upstream.DefaultLoadErrorHandlingPolicy
import androidx.media3.exoplayer.upstream.LoadErrorHandlingPolicy
import androidx.media3.datasource.BaseDataSource
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSourceException
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.HttpDataSource
import java.io.IOException
import java.io.InputStream
import java.io.InterruptedIOException
import java.net.HttpURLConnection
import java.net.URL
import java.util.Collections
import java.util.concurrent.ExecutorService
import java.util.concurrent.Executors
import java.util.concurrent.Future
import java.util.concurrent.TimeUnit

// DOWNLOAD EM VARIAS CONEXOES PARA ARQUIVO DE VIDEO PROGRESSIVO (MKV/MP4).
//
// POR QUE: o Android limita o buffer de recepcao de UMA conexao TCP (na TCL
// Smart TV Pro, tcp_rmem maximo de 2 MB; app comum nao passa de 1 MB por
// socket). A 250 ms de distancia isso da ~20 Mbps por conexao — exatamente os
// 18 Mbps que o teste de velocidade do app media contra o debrid na Europa,
// contra 60 na LG e ~300 num speedtest com servidor perto (medido em
// 30/09/2026: Hetzner EUA 27 Mbps na TV, 97 no Mac da mesma rede). Varias
// conexoes somam: o arquivo vem em pedacos de Range baixados ao mesmo tempo
// e entregues ao ExoPlayer EM ORDEM.
//
// So entra para http(s) que nao seja manifesto/segmento de HLS/DASH (esses ja
// sao pedacos pequenos) e so se o servidor honrar Range (206 com Content-Range).
// Senao, devolve o fluxo da conexao unica, como o DefaultHttpDataSource.
internal class FalhaDownloadParalelo(causa: IOException) : IOException(causa)

// SERVIDOR QUE IGNORA RANGE (05/11/2026, PenguPlay "Arctic": todo link no
// video-downloads.googleusercontent.com responde 200 com o arquivo inteiro a
// qualquer Range). O MKV tem o indice (Cues) no fim; o Media3 pedia a posicao
// dele (~26 GB) e o skip() baixava tudo ate la: "buffering" sem fim, sem erro.
// A sessao do player marca o servidor aqui; ExtratoresSemRange passa a abrir o
// MKV sem ir buscar o Cues (toca do inicio, sem seek). Um pulo grande mesmo
// assim (MP4 com moov no fim, retomada) falha logo em vez de baixar GBs.
class SessaoSemRange { @Volatile var visto = false }

class ServidorSemRange(val posicao: Long, host: String?) :
    IOException("servidor ignora Range ($host): pular $posicao bytes baixaria o arquivo ate la")

// DESTINO DO LINK DO ADDON, por sessao do player. O link do addon (AIOStreams,
// Torrentio, MediaFusion...) redireciona para o CDN do debrid, e cada abertura
// nova do Media3 (o indice no fim do arquivo, a volta ao inicio, cada seek)
// pagava esse redirecionamento de novo: 1-2 s pelo Torrentio, ate 10 s pelo
// MediaFusion no Shield (16/10/2026). Guardado o destino, a abertura seguinte
// vai direto ao CDN; se ele recusar (link vencido, 403/410) ou cair, volta UMA
// vez ao link do addon, que pede um novo. Mesma ideia do cdnlink.c do .tpk
// (PR #567), aqui dentro do proprio DataSource. Nunca loga o destino: o link
// do CDN carrega token.
class DestinosAddon(private val agora: () -> Long = { android.os.SystemClock.elapsedRealtime() }) {
    companion object {
        // O TorBox da ~3 h ao link do CDN; o resto do caminho cobre a sobra.
        const val VALIDADE_MS = 2L * 60 * 60 * 1000
    }
    // A URL original pode trazer credenciais. Basta identificar o mesmo
    // pedido nesta fábrica, sem reter o endereço nem registrar seu resumo.
    private fun identidade(orig: String) =
        java.security.MessageDigest.getInstance("SHA-256").digest(orig.toByteArray())
    private var original: ByteArray? = null
    private var destino: URL? = null
    private var tamanho = -1L
    private var desde = 0L
    private var versao = 0L
    // Veio de outra sessao: o tamanho so confere o destino. Se ele recusar, o
    // addon pode entregar outro arquivo, porque nada deste foi lido ainda.
    private var herdado = false
    // Sessao aberta antes de a fonte ser largada (UltimoDestino.largar).
    internal var serie = 0L

    @Synchronized internal fun herdar(orig: String): DestinosAddon {
        val copia = DestinosAddon(agora)
        if (consultar(orig).destino == null) return copia
        copia.original = original; copia.destino = destino; copia.tamanho = tamanho; copia.desde = desde
        copia.herdado = true
        return copia
    }

    // Um seek e a leitura anterior podem renovar a mesma URL em paralelo.
    // Copie destino e tamanho sob a mesma trava e nao a segure durante o HTTP.
    internal class Consulta(val destino: URL?, val tamanho: Long, val versao: Long)

    @Synchronized internal fun consultar(orig: String): Consulta =
        if (original.contentEquals(identidade(orig)) && agora() - desde in 0L until VALIDADE_MS)
            Consulta(destino, tamanho, versao)
        else Consulta(null, -1L, versao)

    fun buscar(orig: String): URL? = consultar(orig).destino

    // Tamanho do arquivo servido nesta sessão (-1 = desconhecido).
    // Uma resposta "OK" do destino com OUTRO tamanho nao e este arquivo: um
    // CDN vencido pode responder 200 com um clipe de erro em vez de 403.
    fun tamanhoDe(orig: String): Long = consultar(orig).tamanho

    // Só um redirecionamento entre hosts permite pular a origem. Uma URL
    // direta ou um 302 no mesmo host também pode confirmar o tamanho da mídia.
    @Synchronized fun lembrar(orig: String, fim: URL, total: Long = -1L) {
        val o = try { URL(orig) } catch (_: java.net.MalformedURLException) { return }
        if (fim.host.isNullOrEmpty()) return
        val alvo = fim.takeUnless { it.host.equals(o.host, true) }
        if (alvo == null && total <= 0) return
        val chave = identidade(orig)
        herdado = false
        if (original.contentEquals(chave) && alvo?.toExternalForm() == destino?.toExternalForm() &&
            (total <= 0 || total == tamanho) && agora() - desde in 0L until VALIDADE_MS) return
        original = chave; destino = alvo; tamanho = if (total > 0) total else -1L; desde = agora()
        versao++
    }

    // Recusa do CDN invalida o endereco, nao o tamanho ja lido do arquivo.
    // Uma resposta atrasada nao pode invalidar nem substituir uma renovacao.
    @Synchronized internal fun invalidar(orig: String, consulta: Consulta): Long {
        if (versao != consulta.versao || !original.contentEquals(identidade(orig))) return consulta.versao
        destino = null
        if (herdado) tamanho = -1L
        return ++versao
    }

    @Synchronized fun esquecer(orig: String) {
        if (!original.contentEquals(identidade(orig))) return
        original = null
        destino = null
        tamanho = -1L
        versao++
    }

    @Synchronized internal fun confirmar(orig: String, fim: URL, total: Long, anterior: Long) {
        if (versao == anterior) {
            lembrar(orig, fim, total)
        } else {
            val atualizado = consultar(orig).tamanho
            if (atualizado > 0 && total != atualizado)
                throw IOException("arquivo mudou: total=$total esperado=$atualizado")
        }
    }
}

// O destino da ULTIMA sessao que provou ser o titulo, para reabrir a mesma URL
// (voltar a pagina e apertar Play, ou o preparo dela) sem pagar de novo o
// redirecionamento. Uma entrada, so em memoria, da mesma rede e com os mesmos
// cabecalhos. Uma falha do player a apaga: a tentativa seguinte pede um link
// novo ao addon, como antes. Rede tarifada ou desconhecida (0) nunca guarda.
internal class UltimoDestino(private val agora: () -> Long = { android.os.SystemClock.elapsedRealtime() }) {
    private var chave: ByteArray? = null
    private var chaveUrl: ByteArray? = null
    private var largada: ByteArray? = null
    private var serie = 0L
    private var rede = 0L
    private var destinos: DestinosAddon? = null
    private var provado = false

    private fun resumo(texto: String) = java.security.MessageDigest.getInstance("SHA-256").digest(texto.toByteArray())
    private fun identidade(url: String, cabecalhos: String) = resumo(url + "\n" + cabecalhos)

    @Synchronized fun daSessao(url: String, cabecalhos: String, redeAtual: Long): DestinosAddon =
        destinosPara(url, cabecalhos, redeAtual).also { it.serie = serie }

    private fun destinosPara(url: String, cabecalhos: String, redeAtual: Long): DestinosAddon {
        val usado = destinos
        if (usado == null || redeAtual <= 0L || rede != redeAtual ||
            !chave.contentEquals(identidade(url, cabecalhos))) return DestinosAddon(agora)
        // O que so a verificacao viu vale para uma abertura.
        if (!provado) esquecer()
        return usado.herdar(url)
    }

    @Synchronized fun guardar(url: String, cabecalhos: String, redeAtual: Long, usado: DestinosAddon,
                              provou: Boolean = true) {
        if (redeAtual <= 0L || usado.buscar(url) == null) return
        // O "pronto" atrasado de uma sessao ja largada nao guarda o no de novo.
        if (provou && usado.serie < serie && largada.contentEquals(resumo(url))) return
        chaveUrl = resumo(url)
        chave = identidade(url, cabecalhos); rede = redeAtual; destinos = usado; provado = provou
    }

    // A verificacao do C acabou de seguir o redirecionamento desta URL.
    fun conferido(url: String, cabecalhos: String, redeAtual: Long, fim: String) {
        val destino = try { URL(fim) } catch (_: java.net.MalformedURLException) { return }
        if (destino.protocol != "http" && destino.protocol != "https") return
        guardar(url, cabecalhos, redeAtual, DestinosAddon(agora).also { it.lembrar(url, destino) }, provou = false)
    }

    // A falha decidida no C (prazo, travada, rede lenta, troca) nao passa por
    // onPlayerError. So esta URL: a fonte seguinte ja pode estar preparada.
    @Synchronized fun largar(url: String) {
        val alvo = resumo(url)
        if (chaveUrl.contentEquals(alvo)) esquecer()
        largada = alvo; serie++
    }

    @Synchronized fun esquecer() { chave = null; chaveUrl = null; rede = 0L; destinos = null; provado = false }
}

/** Nao repete no Loader o ciclo de tentativas que este DataSource ja esgotou. */
internal class PoliticaErroParalelo(private val previa: Boolean = false) : DefaultLoadErrorHandlingPolicy() {
    override fun getRetryDelayMsFor(loadErrorInfo: LoadErrorHandlingPolicy.LoadErrorInfo): Long {
        if (previa) return C.TIME_UNSET
        var causa: Throwable? = loadErrorInfo.exception
        repeat(16) {
            if (causa is FalhaDownloadParalelo) return C.TIME_UNSET
            causa = causa?.cause ?: return super.getRetryDelayMsFor(loadErrorInfo)
        }
        return super.getRetryDelayMsFor(loadErrorInfo)
    }
}

// Limita tambem os pedacos prontos na fila (4 MiB cada). Recupera o
// paralelismo no primeiro atraso. So alivia depois de tres consumos sem
// espera e com folga confirmada pelo player, sem cancelar bytes ja baixados.
internal class JanelaProgressiva(conexoes: Int, host: String) {
    val capacidade = conexoes.coerceIn(1, if (MediaHttpBudget.limitsPerUser(host))
        MediaHttpBudget.DEBRID_PLAYER else MediaHttpBudget.LIMIT)
    var pedidos = capacidade
        private set
    private var prontos = 0

    fun consumir(pronto: Boolean, folga: Boolean) {
        prontos = if (pronto && folga) minOf(3, prontos + 1) else 0
        pedidos = when {
            !pronto -> capacidade * 2
            prontos >= 3 -> minOf(2, capacidade)
            else -> capacidade
        }
    }
}

class ParaleloDataSource(
    private val ua: String?,
    private val props: Map<String, String>,
    private val conexoes: Int = CONEXOES,
    private val pedaco: Int = PEDACO,
    // StreamFit passivo (PassivoMedidor.kt): conta os bytes LIDOS DO SOCKET
    // por estas transferencias, nunca a entrega de memoria ao ExoPlayer.
    private val medidor: PassivoMedidor? = null,
    private val token: Long = 0L,
    private val destinos: DestinosAddon? = null,
    // Injetaveis para os testes de falha/cancelamento; producao usa a rede real.
    private val novaConexao: (URL) -> HttpURLConnection = { it.openConnection() as HttpURLConnection },
    private val dormir: (Long) -> Unit = { Thread.sleep(it) },
    private val singleConnection: Boolean = false,
    private val closeSockets: Boolean = false,
    private val semRange: SessaoSemRange? = null,
    private val canEase: (() -> Boolean)? = null,
    private val onOrigin: ((String?) -> Unit)? = null,
) : BaseDataSource(true) {

    // ESTATISTICAS AO VIVO (src/estatvivo.h, via NvPlayer.nativeStats): o que
    // ESTAS transferencias contam, por abertura do player (NvPlayer zera). So
    // contadores atomicos, nenhuma alocacao no caminho do byte.
    object Estat {
        val bytes = java.util.concurrent.atomic.AtomicLong()
        val conexoes = java.util.concurrent.atomic.AtomicInteger()
        @Volatile var poolConexoes = -1
        @Volatile var usado = false
        @Volatile var primeiroByteMs = -1
        @Volatile var host = ""
        fun zerar() { bytes.set(0); conexoes.set(0); poolConexoes = -1; usado = false; primeiroByteMs = -1; host = "" }
        fun hostDe(u: URL) {
            val porta = if (u.port < 0 || u.port == u.defaultPort) "" else ":${u.port}"
            host = (u.host ?: "").lowercase() + porta
        }
    }

    companion object {
        private const val TAG = "nuvio-paralelo"
        const val CONEXOES = 4
        // MediaHttpBudget owns permits at each connection open, including probes and redirects.
        const val PEDACO = 4 shl 20           // 4 MB por pedido
        private const val TENTATIVAS = 3
        private val ESPERA_TENTATIVA_MS = longArrayOf(250L, 750L)
        // 502/503/504 do resolvedor do addon costuma passar: no PenguPlay
        // (05/11/2026) 7 de 20 links com 502 abriram na segunda tentativa,
        // um por vez. Espera mais que o backoff de conexao: o 5xx veio rapido.
        private val HTTP_TRANSITORIO = setOf(502, 503, 504)
        internal const val ESPERA_5XX_MS = 1000L
        // Servidor sem Range: pular ate isto ainda e barato (cabecalho, Tracks
        // logo depois do inicio); alem disso, ServidorSemRange.
        internal const val PULO_SEM_RANGE_MAX = 16L shl 20
        // O primeiro pedido e menor: a imagem nao espera 4 MB chegarem.
        private const val PRIMEIRO = 1 shl 20
        private const val DISPARO = 128 shl 10 // evita antecipar MBs so para ler o cabecalho
        private val FAIXA = Regex("""bytes\s+(\d+)-(\d+)/(\d+)""", RegexOption.IGNORE_CASE)
        // Menor pedaco do FIM DO ARQUIVO (ver `cauda` em abrir).
        private const val PEDACO_CAUDA_MIN = 128 shl 10

        // A marca pertence a esta reabertura, nunca à sessão nem ao HTTP.
        // Offset positivo sozinho também ocorre em seeks e na leitura do índice.
        private class Continuacao(val inicio: Long) {
            val pendente = java.util.concurrent.atomic.AtomicBoolean(true)
        }

        internal fun continuarPreparo(s: DataSpec, destino: Uri, lidos: Long, antecipar: Boolean): DataSpec {
            val pedido = s.buildUpon().setUri(destino).setKey(s.key ?: s.uri.toString())
            if (antecipar && lidos > 0 && s.customData == null && s.httpMethod == DataSpec.HTTP_METHOD_GET)
                pedido.setCustomData(Continuacao(s.position + lidos))
            return pedido.build().subrange(lidos)
        }

        // Manifesto e segmento de streaming adaptativo: conexao unica.
        fun previa(uri: Uri): Boolean = uri.host?.lowercase()?.let {
            it == "dzcdn.net" || it.endsWith(".dzcdn.net")
        } == true

        fun serve(uri: Uri): Boolean {
            if (previa(uri)) return false
            val s = uri.scheme ?: return false
            if (!s.equals("http", true) && !s.equals("https", true)) return false
            val p = (uri.path ?: "").lowercase()
            return !(p.endsWith(".m3u8") || p.endsWith(".mpd") || p.endsWith(".ts") ||
                p.endsWith(".m4s") || p.endsWith(".aac") || p.endsWith(".vtt") ||
                p.endsWith(".srt") || p.contains("/manifest"))
        }
    }

    class Factory(private val ua: String?, private val props: Map<String, String>,
                  private val unica: HttpDataSource.Factory,
                  private val medidor: PassivoMedidor? = null,
                  private val token: Long = 0L,
                  private val semRange: SessaoSemRange? = null,
                  private val canEase: (() -> Boolean)? = null,
                  private val onOrigin: ((String?) -> Unit)? = null,
                  // Uma fabrica por sessao do player (NvPlayer): o destino vale para
                  // todas as aberturas dela. O preparo ja pode te-lo resolvido.
                  private var destinos: DestinosAddon = DestinosAddon(),
                  // Rede fraca: um pedido continuo. Com 3 pedacos de 4 MB ao mesmo tempo a
                  // 6 Mb/s, cada salto esperava 16 s pelo primeiro (TCL, 02/01/2027).
                  private val umaConexao: Boolean = false) : DataSource.Factory {
        private var nova = true
        private var mesmaRede: (() -> Boolean)? = null
        private val experiment = if (umaConexao) 1 else 0

        // Sem a sonda duplicada, um seek imediato ao Cues também precisa
        // limitar o Range ao EOF. Só a fábrica nova desta sessão pode receber
        // o tamanho. Nunca substitua uma resolução ou abertura concorrente.
        @Synchronized internal fun confirmarPreparo(uri: Uri, total: Long, vigente: () -> Boolean): Boolean {
            if (!nova || total <= 0L || !vigente()) return false
            val chave = uri.toString()
            val origem = try { URL(chave) } catch (_: java.net.MalformedURLException) { return false }
            if (origem.host.isNullOrEmpty()) return false
            destinos.lembrar(chave, origem, total)
            mesmaRede = vigente
            nova = false
            return true
        }

        @Synchronized internal fun conheceDestino(uri: Uri) = destinos.buscar(uri.toString()) != null

        @Synchronized override fun createDataSource(): DataSource {
            nova = false
            if (mesmaRede?.invoke() == false) destinos = DestinosAddon()
            mesmaRede = null
            return Seletor(ua, props, unica.createDataSource(), medidor,
                token, destinos, experiment, semRange, canEase, onOrigin)
        }
    }

    // Escolhe por pedido: paralelo para arquivo progressivo, unica para o resto.
    // Os ouvintes de transferencia (medidor de banda do ExoPlayer) vao para os dois.
    private class Seletor(private val ua: String?, private val props: Map<String, String>,
                          private val unica: DataSource,
                          private val medidor: PassivoMedidor?, private val token: Long,
                          private val destinos: DestinosAddon, private val experiment: Int,
                          private val semRange: SessaoSemRange?,
                          private val canEase: (() -> Boolean)?,
                          private val onOrigin: ((String?) -> Unit)?) : DataSource {
        private var atual: DataSource? = null
        private val ouvintes = ArrayList<androidx.media3.datasource.TransferListener>()
        override fun open(dataSpec: DataSpec): Long {
            val d = if (serve(dataSpec.uri)) ParaleloDataSource(ua, props, medidor = medidor, token = token, destinos = destinos,
                singleConnection = experiment and 1 != 0, closeSockets = experiment and 2 != 0, semRange = semRange,
                canEase = canEase, onOrigin = onOrigin).also { p ->
                for (o in ouvintes) p.addTransferListener(o)
            } else unica
            atual = d
            return d.open(dataSpec)
        }
        override fun read(buffer: ByteArray, offset: Int, length: Int): Int =
            atual?.read(buffer, offset, length) ?: C.RESULT_END_OF_INPUT
        override fun getUri(): Uri? = atual?.uri
        override fun getResponseHeaders(): Map<String, List<String>> = atual?.responseHeaders ?: emptyMap()
        override fun close() { try { atual?.close() } finally { atual = null } }
        override fun addTransferListener(transferListener: androidx.media3.datasource.TransferListener) {
            ouvintes.add(transferListener)
            unica.addTransferListener(transferListener)
        }
    }

    private var uri: Uri? = null
    private var urlFinal: URL? = null
    private var pos = 0L          // proximo byte a entregar
    private var fim = C.LENGTH_UNSET.toLong()  // exclusivo, ou desconhecido na conexao unica
    private var total = C.LENGTH_UNSET.toLong()
    private var exec: ExecutorService? = null
    // A sonda progressiva e entregue diretamente ao extrator. O pool comeca
    // na faixa seguinte, sem reter o primeiro MB nem baixa-lo de novo.
    private var sondaAte = 0L
    private var anteciparEm = 0L
    private var janelaLeitura: JanelaProgressiva? = null
    private val pedidos = java.util.concurrent.ConcurrentHashMap<Long, Future<ByteArray>>() // inicio -> dados
    private var proximoPedido = 0L
    private var pedacoAtual = pedaco
    private var buf: ByteArray? = null
    private var bufIni = 0L
    // Conexao unica ou trecho inicial da sonda progressiva.
    private var unicaCon: HttpURLConnection? = null
    private var unicaIn: InputStream? = null
    private var unicaOrigem: String? = null
    private val origemInvalidada = java.util.concurrent.atomic.AtomicBoolean()
    private var aberto = false
    @Volatile private var fechado = false
    // Future.cancel(true) nao interrompe connect/read de HttpURLConnection em
    // todos os Androids. Guardar as conexoes permite que close() as desconecte.
    private val ativas = Collections.newSetFromMap(
        java.util.concurrent.ConcurrentHashMap<HttpURLConnection, Boolean>())

    private class Cancelamento(causa: Throwable? = null) : InterruptedIOException("cancelado") {
        init { if (causa != null) initCause(causa) }
    }

    private fun cancelado(causa: Throwable? = null): InterruptedIOException = Cancelamento(causa)

    private fun foiCancelado(e: IOException): Boolean =
        fechado || Thread.currentThread().isInterrupted || e is Cancelamento

    private fun conferirCancelamento() {
        if (fechado || Thread.currentThread().isInterrupted) throw cancelado()
    }

    private fun desconectar(c: HttpURLConnection?) {
        if (c == null || !ativas.remove(c)) return
        MediaHttpBudget.close(c)
    }

    private fun esperarTentativa(indice: Int, atrasoMs: Long = -1L) {
        conferirCancelamento()
        val ms = if (atrasoMs >= 0) atrasoMs
                   else ESPERA_TENTATIVA_MS[indice.coerceAtMost(ESPERA_TENTATIVA_MS.lastIndex)]
        if (ms <= 0) return
        try { dormir(ms) }
        catch (e: InterruptedException) { Thread.currentThread().interrupt(); throw cancelado(e) }
        conferirCancelamento()
    }

    private fun hostDebridLongo(host: String?): Boolean {
        val h = host?.lowercase(java.util.Locale.US) ?: return false
        return h == "real-debrid.com" || h.endsWith(".real-debrid.com")
            || h == "alldebrid.com" || h.endsWith(".alldebrid.com")
            || h == "torbox.app" || h.endsWith(".torbox.app")
            || h == "premiumize.me" || h.endsWith(".premiumize.me")
    }

    private fun timeoutsParaHost(host: String?): Pair<Int, Int> {
        if (hostDebridLongo(host)) return 25000 to 60000
        return 15000 to 20000
    }

    // The refusal pause (rede.c #385) is for the side readers only, as on the .tpk: the player never waits on it.
    // A connection the player gets refused still opens it (conectar: MediaHttpBudget.recusou), so the subtitle
    // prefetch and the thumbnails leave that debrid node to the player.
    private fun conectar1(u: URL, ini: Long, ultimo: Long, orcamentoMs: Int = -1): HttpURLConnection {
        conferirCancelamento()
        if (orcamentoMs >= 0 && orcamentoMs <= 0) throw IOException("debrid timeout total")
        val inicioCon = android.os.SystemClock.elapsedRealtime()
        val c = MediaHttpBudget.open(u, "player", novaConexao) {
            conferirCancelamento()
            if (orcamentoMs >= 0 &&
                android.os.SystemClock.elapsedRealtime() - inicioCon >= orcamentoMs)
                throw IOException("debrid timeout total")
        }
        ativas.add(c)
        if (fechado) { desconectar(c); throw cancelado() }
        val (connectMs, readMs) = timeoutsParaHost(u.host)
        val connect = if (orcamentoMs >= 0) minOf(connectMs, orcamentoMs) else connectMs
        val read = if (orcamentoMs >= 0) minOf(readMs, orcamentoMs) else readMs
        c.connectTimeout = connect
        c.readTimeout = read
        if (connectMs > 15000) Log.i("ParaleloDataSource", "[debrid] timeouts connect=${connect}ms read=${read}ms host=${u.host}")
        // Redirecionamento seguido A MAO (conectar): o HttpURLConnection nao
        // segue troca de protocolo (https -> http), e o AIOStreams/ElfHosted faz
        // exatamente isso — a fonte ficava em "Opening source" com um 302.
        c.instanceFollowRedirects = false
        if (ua != null) c.setRequestProperty("User-Agent", ua)
        for ((k, v) in props) c.setRequestProperty(k, v)
        c.setRequestProperty("Accept-Encoding", "identity")
        if (closeSockets) c.setRequestProperty("Connection", "close")
        c.setRequestProperty("Range", if (ultimo >= 0) "bytes=$ini-$ultimo" else "bytes=$ini-")
        return c
    }

    private fun conectar(u0: URL, ini: Long, ultimo: Long): HttpURLConnection {
        var u = u0
        val t0 = android.os.SystemClock.elapsedRealtime()
        val (connectCap, _) = timeoutsParaHost(u0.host)
        val limiteMs = if (connectCap > 15000) connectCap else -1
        repeat(10) {
            val restante = if (limiteMs >= 0) limiteMs - (android.os.SystemClock.elapsedRealtime() - t0).toInt() else -1
            if (limiteMs >= 0 && restante <= 0) throw IOException("debrid timeout total")
            val t0hop = android.os.SystemClock.elapsedRealtime()
            val c = conectar1(u, ini, ultimo, restante)
            val code = try { c.responseCode } catch (e: IOException) {
                if (!foiCancelado(e)) MediaHttpBudget.recusou(u, e)
                desconectar(c)
                throw e
            }
            MediaHttpBudget.atendeu(u)
            if (fechado) { desconectar(c); throw cancelado() }
            Estat.primeiroByteMs = (android.os.SystemClock.elapsedRealtime() - t0hop).toInt()
            if (code in 300..399 && code != 304) {
                val loc = c.getHeaderField("Location")
                desconectar(c)
                if (loc.isNullOrEmpty()) throw IOException("HTTP $code sem Location")
                val rest2 = if (limiteMs >= 0) limiteMs - (android.os.SystemClock.elapsedRealtime() - t0).toInt() else -1
                if (limiteMs >= 0 && rest2 <= 0) throw IOException("debrid timeout total")
                u = URL(u, loc)
                return@repeat
            }
            Estat.hostDe(c.url)
            return c
        }
        throw IOException("redirecionamentos demais")
    }

    // A abertura inicial depois de um seek antes nao tinha retry algum. Um
    // ConnectException escapava daqui e encerrava a fonte, embora os pedacos
    // posteriores aparentassem ter TENTATIVAS. Mantem o retry no Loader (nao no
    // fio do player) e curto o bastante para nao esconder uma rota morta.
    internal fun conectarComRetry(u: URL, ini: Long, ultimo: Long, atrasoPrimeiraMs: Long = -1L,
                                  tamanhoEsperado: Long = -1L): HttpURLConnection {
        var erro: IOException? = null
        repeat(TENTATIVAS) { tentativa ->
            try {
                val c = conectar(u, ini, ultimo)
                val code = c.responseCode
                // Um destino novo que serve outra faixa consome uma tentativa
                // normal do link original, sem iniciar outro ciclo de retries.
                if ((code == 206 && !u.host.equals(c.url.host, true)) ||
                    (tamanhoEsperado > 0 && code in 200..299))
                    tamanhoDoDestino(c, ini, ultimo, tamanhoEsperado)
                if (code !in HTTP_TRANSITORIO || tentativa + 1 >= TENTATIVAS) return c
                // 5xx do resolvedor: devolve a conexao e tenta de novo; na
                // ultima tentativa o codigo segue para quem chamou decidir.
                Log.w(TAG, "HTTP $code em ${u.host} (${tentativa + 1}/$TENTATIVAS); tentando de novo")
                desconectar(c)
                esperarTentativa(tentativa, ESPERA_5XX_MS)
                return@repeat
            }
            catch (e: IOException) {
                erro = e
                // SocketTimeoutException tambem herda InterruptedIOException:
                // so a nossa sentinela (ou close/interrupcao real) cancela.
                if (foiCancelado(e)) throw cancelado(e)
                if (tentativa + 1 < TENTATIVAS) {
                    Log.w(TAG, "conexao ${tentativa + 1}/$TENTATIVAS falhou em ${u.host}; tentando de novo")
                    esperarTentativa(tentativa, if (tentativa == 0) atrasoPrimeiraMs else -1L)
                }
            }
        }
        throw FalhaDownloadParalelo(erro ?: IOException("conexao falhou"))
    }

    // Abertura pelo destino ja conhecido do link do addon; recusa ou queda
    // volta ao link do addon com o retry normal, e o destino novo fica guardado.
    private fun abrirSonda(chave: String, ini: Long, ultimo: Long,
                           consulta: DestinosAddon.Consulta?): HttpURLConnection {
        val original = URL(chave)
        val guardado = consulta?.destino
        var esperado = consulta?.tamanho ?: -1L
        var versao = consulta?.versao ?: -1L
        if (consulta != null && guardado != null) {
            var c: HttpURLConnection? = null
            try {
                c = conectar(guardado, ini, ultimo)
                val visto = tamanhoDoDestino(c, ini, ultimo, esperado)
                if (c.responseCode == 200 || c.responseCode == 206 && visto > 0) {
                    destinos?.confirmar(chave, c.url, visto, versao)
                    Log.i(TAG, "destino guardado: ${guardado.host} direto, sem passar por ${original.host}")
                    return c
                }
                Log.i(TAG, "destino guardado recusou (HTTP ${c.responseCode}); de volta a ${original.host}")
                desconectar(c)
            } catch (e: IOException) {
                desconectar(c)
                if (foiCancelado(e)) throw cancelado(e)
                Log.i(TAG, "destino guardado falhou (${e.javaClass.simpleName}); de volta a ${original.host}")
            }
            versao = destinos?.invalidar(chave, consulta) ?: -1L
            if (destinos?.tamanhoDe(chave) == -1L) esperado = -1L
        }
        val c = conectarComRetry(original, ini, ultimo, 0L, esperado)
        // conectarComRetry já validou os destinos externos e as reaberturas.
        // Valide também a primeira faixa direta antes de publicar o tamanho.
        // Um 200 direto pode ser um aviso ou um servidor que ignora Range.
        if (destinos != null) {
            val mesmoHost = original.host.equals(c.url.host, true)
            val visto = totalDe(c)
            if (c.responseCode == 206 && visto > 0 || c.responseCode == 200 && !mesmoHost) {
                if (mesmoHost && esperado <= 0) fimDaFaixa(c, ini, ultimo, visto)
                conferirCancelamento()
                destinos.confirmar(chave, c.url, visto, versao)
            }
        }
        return c
    }

    // Um CDN vencido pode manter o tamanho total e ignorar o offset.
    // Libera a vaga antes de voltar ao link do addon, inclusive sem backoff.
    private fun tamanhoDoDestino(c: HttpURLConnection, ini: Long, ultimo: Long, esperado: Long): Long {
        try {
            val tamanho = totalDe(c)
            if (esperado > 0 && c.responseCode in 200..299 && tamanho != esperado)
                throw IOException("Content-Range invalido: total=$tamanho esperado=$esperado")
            if (c.responseCode == 206 && tamanho > 0) fimDaFaixa(c, ini, ultimo, tamanho)
            return tamanho
        } catch (e: IOException) {
            desconectar(c)
            throw e
        }
    }

    // InputStream.skip pode pular menos que o pedido (ou 0 sem ser o fim):
    // repete, e le quando skip nao anda. Fim antes da posicao e EOF.
    private fun pular(entrada: InputStream, n: Long) {
        var falta = n
        val lixo = ByteArray(64 shl 10)
        while (falta > 0) {
            conferirCancelamento()
            val pulou = entrada.skip(falta)
            if (pulou > 0) { falta -= pulou; continue }
            val lidos = entrada.read(lixo, 0, minOf(falta, lixo.size.toLong()).toInt())
            if (lidos < 0) throw java.io.EOFException("fim antes da posicao $n (servidor sem Range)")
            falta -= lidos
        }
    }

    // Tamanho do arquivo inteiro segundo a resposta: o total do Content-Range
    // num 206, o corpo num 200 (o servidor ignorou o Range). -1 se nao se sabe.
    private fun totalDe(c: HttpURLConnection): Long = when (c.responseCode) {
        206 -> (c.getHeaderField("Content-Range") ?: "").substringAfter('/', "").trim().toLongOrNull() ?: -1L
        200 -> c.contentLengthLong.takeIf { it > 0 } ?: -1L
        else -> -1L
    }

    // O proximo pedido parte deste limite, inclusive se o CDN encurtar
    // a sonda. Nunca montar um arquivo com bytes de outro offset.
    private fun fimDaFaixa(c: HttpURLConnection, ini: Long, ultimo: Long, tamanho: Long): Long {
        val campos = FAIXA.matchEntire(c.getHeaderField("Content-Range")?.trim().orEmpty())?.groupValues
        val inicio = campos?.get(1)?.toLongOrNull()
        val ate = campos?.get(2)?.toLongOrNull()
        val informado = campos?.get(3)?.toLongOrNull()
        if (inicio == null || ate == null || informado == null)
            throw IOException("Content-Range invalido para $ini-$ultimo: sintaxe")
        if (inicio != ini)
            throw IOException("Content-Range invalido para $ini-$ultimo: inicio=$inicio")
        if (informado != tamanho)
            throw IOException("Content-Range invalido para $ini-$ultimo: total=$informado esperado=$tamanho")
        if (ate < ini || ate >= tamanho || (ultimo >= 0 && ate > ultimo))
            throw IOException("Content-Range invalido para $ini-$ultimo: fim=$ate total=$tamanho")
        return ate + 1
    }

    private fun iniciar(dataSpec: DataSpec, origem: String?) {
        conferirCancelamento()
        if (!origemInvalidada.get()) onOrigin?.invoke(origem)
        aberto = true
        transferStarted(dataSpec)
    }

    override fun open(dataSpec: DataSpec): Long {
        // Conectar, esperar o primeiro byte e baixar o primeiro pedaco e
        // transferencia ativa (o tempo entra na cobertura do segundo).
        medidor?.inicio(token)
        Estat.usado = true
        Estat.poolConexoes = conexoes
        Estat.conexoes.incrementAndGet()
        try { return abrir(dataSpec) }
        catch (e: IOException) {
            val cancelled = foiCancelado(e)
            close() // release probes/workers even when open fails before returning a usable source
            if (cancelled) throw cancelado(e) else throw e
        }
        finally { Estat.conexoes.decrementAndGet(); medidor?.fim(token) }
    }

    private fun abrir(dataSpec: DataSpec): Long {
        fechado = false
        origemInvalidada.set(false)
        uri = dataSpec.uri
        transferInitializing(dataSpec)
        Log.i(TAG, "abrindo ${dataSpec.uri.host} a partir de ${dataSpec.position}")
        pos = dataSpec.position
        fim = pos
        total = C.LENGTH_UNSET.toLong()
        pedacoAtual = pedaco
        val pedido = dataSpec.length
        val chave = dataSpec.uri.toString()
        val consulta = destinos?.consultar(chave)
        var conhecido = consulta?.tamanho ?: -1L
        if (conhecido > 0 && pos > conhecido)
            throw DataSourceException(PlaybackException.ERROR_CODE_IO_READ_POSITION_OUT_OF_RANGE)
        if (pedido == 0L || pos == conhecido) {
            // Abertura exatamente no EOF e valida, sem Range invertido nem HTTP.
            aberto = true
            transferStarted(dataSpec)
            return pedido.coerceAtLeast(0)
        }
        if (pedido > Long.MAX_VALUE - pos) throw IOException("janela de leitura invalida")
        // A sonda cabe no que foi pedido, mas nunca passa de PRIMEIRO: um
        // buraco do cache maior que a janela (seek para tras sobre regiao
        // sem cache) entraria inteiro num ByteArray so, na thread de quem
        // chamou, antes do pool existir.
        // Alguns CDNs ecoam no Content-Range o fim solicitado mesmo alem do
        // EOF. Limite a faixa ANTES da primeira conexao e de qualquer renovacao.
        val tamanhoPrimeiro = if (singleConnection) pedido
            else if (pedido < 0) PRIMEIRO.toLong() else minOf(pedido, PRIMEIRO.toLong())
        val primeiroUltimo = when {
            conhecido > 0 && (tamanhoPrimeiro < 0 || tamanhoPrimeiro >= conhecido - pos) -> conhecido - 1
            tamanhoPrimeiro < 0 -> -1L
            else -> pos + minOf(tamanhoPrimeiro - 1, Long.MAX_VALUE - pos)
        }
        // Primeiro pedaco pela URL original: segue os redirecionamentos do debrid
        // uma vez so; os pedacos seguintes vao direto ao endereco final. Uma
        // abertura seguinte da mesma sessao ja comeca no destino (DestinosAddon).
        val c = abrirSonda(chave, pos, primeiroUltimo, consulta)
        if (consulta?.destino != null) conhecido = destinos?.tamanhoDe(chave) ?: -1L
        val code = c.responseCode
        if (code == 206) total = totalDe(c)
        else if (code == 200 && conhecido > 0) total = conhecido
        val fimSonda = if (code == 206 && total > 0)
            fimDaFaixa(c, pos, primeiroUltimo, total) else -1L
        if(AudioFeedDiagnostics.enabled) {
            val hash=java.security.MessageDigest.getInstance("SHA-256").digest(c.url.toString().toByteArray()).joinToString("") {"%02x".format(it)}
            Log.i("AudioFeedTrace","source totalBytes=$total resourceUrlSha256=$hash http=$code start=$pos")
        }
        // Janela que ESTA abertura pode servir: o tamanho que o ExoPlayer
        // pediu ou, na abertura progressiva comum (length UNSET), o resto do
        // arquivo — nunca o pedaco de sonda, senao nenhuma abertura comum
        // caberia no paralelo e tudo viraria conexao unica.
        val janela = when {
            total > 0 && pedido != C.LENGTH_UNSET.toLong() -> minOf(pedido, total - pos)
            pedido != C.LENGTH_UNSET.toLong() -> pedido
            total > 0 -> total - pos
            else -> C.LENGTH_UNSET.toLong()
        }
        // Media3 pede o comprimento do DataSpec no retorno de open(), mas
        // read() so pode entregar ate o fim real do recurso.
        val comprimento = if (pedido >= 0) pedido else janela
        val paralelo = !singleConnection && code == 206 && total > 0 && janela > pedaco.toLong() * 2
        // FIM DO ARQUIVO: o indice do MKV (Cues) e o moov do MP4 ficam nos
        // ultimos MB, e o Media3 vai ate la ANTES do primeiro quadro. Pela
        // conexao unica, os 4 MB finais de um remux de 50 GB levaram 24 s no
        // Shield (Ant-Man, 16/10/2026: 170 KB/s naquele trecho do TorBox) e a
        // imagem esperou tudo; os 612 KB finais de outro remux, 5,3 s. Uma
        // janela que vai ate o fim e tem mais de dois pedacos minimos vai pelo
        // pool: a sonda fica com a sua parte e o resto se divide entre as
        // outras conexoes, todas ao mesmo tempo.
        val cauda = !singleConnection && !paralelo && code == 206 && total > 0 &&
            janela > PEDACO_CAUDA_MIN.toLong() * 2 && pos + janela >= total
        if (!paralelo && !cauda) {
            Estat.poolConexoes = 1
            val motivo = if (code != 206) "sem Range" else if (total <= 0) "tamanho desconhecido" else "janela pequena"
            Log.i(TAG, "conexao unica: $motivo, HTTP $code, total=$total, pos=$pos (${dataSpec.uri.host})")
            // Sem Range (ou pequeno demais para valer a pena): conexao unica.
            if (code == 206 || code == 200) {
                // 206 so da sonda: reabre ate o fim da janela pedida (sem teto
                // se ela e o arquivo inteiro). Janela que cabe na sonda segue.
                val coberta = if (fimSonda >= 0) fimSonda - pos >= janela
                    else pedido != C.LENGTH_UNSET.toLong() && pedido <= PRIMEIRO
                val uc = if (!singleConnection && code == 206 && !coberta) {
                    // A sonda acabou de resolver o destino: reabre nele.
                    val alvo = c.url
                    desconectar(c)
                    conectarComRetry(alvo, pos, if (janela < 0) -1 else pos + janela - 1,
                        tamanhoEsperado = total)
                } else c
                unicaCon = uc
                if (uc !== c && uc.responseCode == 206 && total > 0 &&
                    fimDaFaixa(uc, pos, pos + janela - 1, total) < pos + janela)
                    throw IOException("Content-Range curto na reabertura")
                if (uc.responseCode !in 200..299) {
                    val erro = HttpDataSource.InvalidResponseCodeException(
                        uc.responseCode, uc.responseMessage, null, uc.headerFields, dataSpec, ByteArray(0))
                    desconectar(uc)
                    unicaCon = null
                    throw erro
                }
                if (uc.responseCode == 200) {
                    // Todo pedido daqui leva Range: 200 = o servidor o ignora.
                    if (semRange != null && !semRange.visto) {
                        semRange.visto = true
                        Log.w(TAG, "servidor ignora Range (${uc.url.host}): MKV sem busca do Cues, sem seek")
                    }
                    if (pos > PULO_SEM_RANGE_MAX) {
                        desconectar(uc)
                        unicaCon = null
                        throw ServidorSemRange(pos, uc.url.host)
                    }
                }
                val entrada = uc.inputStream
                unicaIn = entrada
                unicaOrigem = PassivoMedidor.origemDe(uc.url)
                if (uc.responseCode == 200 && pos > 0) pular(entrada, pos)   // servidor ignorou Range
                // O cache pode pedir um buraco de poucos bytes no meio do
                // arquivo. Mesmo um 200 depois de uma sonda 206 tem de terminar
                // ali, sem avancar sobre a proxima faixa ja armazenada.
                fim = if (janela < 0) C.LENGTH_UNSET.toLong() else pos + janela
                iniciar(dataSpec, unicaOrigem)
                return comprimento
            }
            val msg = c.responseMessage
            val hdr = c.headerFields
            desconectar(c)
            throw HttpDataSource.InvalidResponseCodeException(code, msg, null, hdr, dataSpec, ByteArray(0))
        }
        urlFinal = c.url
        fim = pos + janela
        val leitura = JanelaProgressiva(conexoes, c.url.host)
        val capacidade = leitura.capacidade
        Estat.poolConexoes = capacidade
        exec = Executors.newFixedThreadPool(capacidade)
        if (paralelo) {
            // Entrega o cabecalho assim que chegar. Um seek imediato para o
            // indice pode dispensar todas as conexoes seguintes desta abertura.
            janelaLeitura = leitura
            sondaAte = fimSonda
            anteciparEm = pos + DISPARO
            proximoPedido = sondaAte
            unicaCon = c
            unicaIn = c.inputStream
            unicaOrigem = PassivoMedidor.origemDe(c.url)
            iniciar(dataSpec, unicaOrigem)
            // A sonda 206 validada já ocupa uma vaga. Antecipar apenas os
            // dois próximos pedidos, dentro da mesma janela e do mesmo pool.
            val continuacao = dataSpec.customData as? Continuacao
            if (continuacao?.inicio == pos && continuacao.pendente.compareAndSet(true, false))
                encher(minOf(2, capacidade - 1))
            Log.i(TAG, "paralelo: $capacidade conexoes, pedaco ${pedaco shr 20} MB, ${(fim - pos) shr 20} MB a partir de $pos")
            return comprimento
        }
        // No fim do arquivo a sonda le so a sua parte (o pedido dela ja foi ate
        // PRIMEIRO; o resto daquela resposta e descartado ao desconectar).
        val parte = ((fim - pos + capacidade - 1) / capacidade)
            .coerceIn(PEDACO_CAUDA_MIN.toLong(), PRIMEIRO.toLong())
        val sondaFim = minOf(fimSonda, fim, pos + parte)
        val outras = (capacidade - 1).coerceAtLeast(1)
        val resto = fim - sondaFim
        pedacoAtual = ((resto + outras - 1) / outras)
            .coerceIn(PEDACO_CAUDA_MIN.toLong(), pedaco.toLong()).toInt()
        proximoPedido = sondaFim
        encher(capacidade)
        val primeiro = try { lerTudo(c, sondaFim - pos) } finally { desconectar(c) }
        if (primeiro.size.toLong() != sondaFim - pos)
            throw IOException("sonda curta: ${primeiro.size} de ${sondaFim - pos}")
        bufIni = pos
        buf = primeiro
        iniciar(dataSpec, PassivoMedidor.origemDe(c.url))
        Log.i(TAG, "paralelo no fim do arquivo: ${fim - pos} bytes, pedaco ${pedacoAtual shr 10} KB a partir de $pos")
        return comprimento
    }

    // `limite` >= 0: para ali (o resto da resposta fica para quem desconectar).
    private fun lerTudo(c: HttpURLConnection, limite: Long = -1L): ByteArray {
        val esperado = c.contentLengthLong
        val origem = PassivoMedidor.origemDe(c.url)
        conferirCancelamento()
        return c.inputStream.use { inp ->
            ProgressiveBodyReader.read(inp,esperado,limite,pedaco,::conferirCancelamento,{ n ->
                medidor?.bytes(token, origem, n)
                Estat.bytes.addAndGet(n.toLong())
            })
        }
    }

    // Nao cancela pedidos ao reduzir a janela. Apenas espera a fila drenar.
    @Synchronized private fun encher(limite: Int = janelaLeitura?.pedidos ?: MediaHttpBudget.LIMIT) {
        conferirCancelamento()
        val ex = exec ?: return
        val u = urlFinal ?: return
        while (pedidos.size < limite && proximoPedido < fim) {
            val ini = proximoPedido
            val ult = minOf(fim, ini + pedacoAtual) - 1
            pedidos[ini] = ex.submit<ByteArray> {
                baixar(u,ini,ult)
            }
            proximoPedido = ult + 1
        }
    }

    private fun baixar(u: URL, ini: Long, ult: Long): ByteArray {
        var ultimoErro: IOException? = null
        repeat(TENTATIVAS) {
            conferirCancelamento()
            // Uma conexao paralela ativa, do connect ao ultimo byte. As outras
            // somam no mesmo segundo do medidor; nada e contado duas vezes.
            medidor?.inicio(token)
            Estat.conexoes.incrementAndGet()
            var c: HttpURLConnection? = null
            try {
                c = conectar(u, ini, ult)
                if (c.responseCode != 206) throw IOException("HTTP ${c.responseCode} no pedaco $ini-$ult")
                if (total > 0 && fimDaFaixa(c, ini, ult, total) != ult + 1)
                    throw IOException("Content-Range curto no pedaco $ini-$ult")
                // Uma faixa seguinte pode redirecionar de novo. A velocidade
                // da sonda deixa de justificar uma partida antecipada.
                if (onOrigin != null && c.url !== u && !origemInvalidada.get() &&
                    PassivoMedidor.origemDe(c.url) != PassivoMedidor.origemDe(u)) {
                    conferirCancelamento()
                    if (origemInvalidada.compareAndSet(false, true)) onOrigin.invoke(null)
                }
                val d = lerTudo(c, ult - ini + 1)
                if (d.size.toLong() != ult - ini + 1) throw IOException("pedaco curto: ${d.size} de ${ult - ini + 1}")
                return d
            } catch (e: IOException) {
                ultimoErro = e
                if (foiCancelado(e)) throw cancelado(e)
            } finally {
                desconectar(c)
                Estat.conexoes.decrementAndGet()
                medidor?.fim(token)
            }
            if (it + 1 < TENTATIVAS) esperarTentativa(it)
        }
        throw FalhaDownloadParalelo(ultimoErro ?: IOException("pedaco $ini-$ult falhou"))
    }

    override fun read(buffer: ByteArray, offset: Int, length: Int): Int {
        if (length == 0) return 0
        conferirCancelamento()
        unicaIn?.let { inp ->
            // Conexao unica: so o tempo DENTRO do read e transferencia (um
            // stall bloqueia aqui); o intervalo entre reads e o ExoPlayer
            // parado com o buffer cheio, e nao conta.
            val fimSonda = sondaAte
            val sonda = fimSonda > pos
            val ate = if (sonda) fimSonda else fim
            if (ate >= 0 && pos >= ate) return C.RESULT_END_OF_INPUT
            val limite = if (ate >= 0) minOf(length.toLong(), ate - pos).toInt() else length
            conferirCancelamento()
            medidor?.inicio(token)
            Estat.conexoes.incrementAndGet()
            val n = try { inp.read(buffer, offset, limite).also { conferirCancelamento() } }
                catch (e: IOException) { if (foiCancelado(e)) throw cancelado(e) else throw e }
                finally { Estat.conexoes.decrementAndGet(); medidor?.fim(token) }
            if (n < 0) {
                if (ate >= 0) throw java.io.EOFException("leitura curta: faltaram ${ate - pos} bytes")
                return C.RESULT_END_OF_INPUT
            }
            if (n == 0) throw IOException("leitura sem progresso")
            medidor?.bytes(token, unicaOrigem, n)
            Estat.bytes.addAndGet(n.toLong())
            pos += n
            if (sonda) {
                if (pos == ate) {
                    try { inp.close() } catch (_: IOException) {}
                    unicaIn = null
                    unicaOrigem = null
                    desconectar(unicaCon)
                    unicaCon = null
                    encher()
                } else if (pos >= anteciparEm && pos - n < anteciparEm) {
                    // A propria sonda ainda ocupa uma vaga.
                    encher((janelaLeitura?.capacidade ?: 1) - 1)
                }
            }
            bytesTransferred(n)
            return n
        }
        if (pos >= fim) return C.RESULT_END_OF_INPUT

        var b = buf
        if (b == null || pos >= bufIni + b.size) {
            // Manter o pedido na fila durante get() permite a close() cancela-lo.
            val f = pedidos[pos] ?: run { encher(); pedidos[pos] }
                ?: throw IOException("pedaco $pos nao foi pedido")
            janelaLeitura?.let { janela ->
                val pronto = f.isDone
                janela.consumir(pronto, pronto && canEase?.invoke() == true)
                if (!pronto) encher()
            }
            b = try { f.get(60, TimeUnit.SECONDS) }
                catch (e: java.util.concurrent.ExecutionException) { throw (e.cause as? IOException) ?: IOException(e.cause) }
                catch (e: java.util.concurrent.TimeoutException) { throw IOException("pedaco $pos demorou mais de 60 s") }
                catch (e: InterruptedException) { Thread.currentThread().interrupt(); throw cancelado(e) }
                catch (e: java.util.concurrent.CancellationException) { throw cancelado(e) }
            conferirCancelamento()
            pedidos.remove(pos)
            buf = b; bufIni = pos
            encher()
        }
        val off = (pos - bufIni).toInt()
        val n = minOf(length, b!!.size - off)
        System.arraycopy(b, off, buffer, offset, n)
        pos += n
        bytesTransferred(n)
        return n
    }

    override fun getUri(): Uri? = uri

    override fun close() {
        fechado = true
        synchronized(this) {
            exec?.shutdownNow()
            exec = null
            for (f in pedidos.values) f.cancel(true)
            pedidos.clear()
        }
        // Interrompe connect/read antigos imediatamente ao buscar outra posicao.
        // Iterate the concurrent set directly: Kotlin toList() has a size==1 fast path
        // that races a worker removing the last connection (NoSuchElementException).
        for (c in ativas) desconectar(c)
        buf = null
        janelaLeitura = null
        sondaAte = 0L
        try { unicaIn?.close() } catch (_: IOException) {}
        unicaIn = null
        unicaOrigem = null
        desconectar(unicaCon)
        unicaCon = null
        if (aberto) { aberto = false; transferEnded() }
        uri = null
    }
}
