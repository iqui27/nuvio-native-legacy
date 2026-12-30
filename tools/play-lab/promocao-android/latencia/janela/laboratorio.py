"""Instrumenta somente a cópia J extraída pelo preparar.sh. Nunca edita o aplicativo."""
import hashlib
from pathlib import Path
import sys


def origem(caminho, sha):
    conteudo = caminho.read_bytes()
    if hashlib.sha256(conteudo).hexdigest() != sha:
        raise ValueError("Amostra diferente da revisão ensaiada")
    return conteudo.decode()


def troca(texto, antes, depois):
    if texto.count(antes) != 1:
        raise ValueError("Ponto de instrumentação ausente ou ambíguo")
    return texto.replace(antes, depois)


def leitor(codigo):
    return troca(codigo, "                ateFim = disponivel <= length", """
                // Somente a janela já aprovada pela correção B. A fábrica
                // recebeu o tamanho, sem pular a origem para o próximo seek.
                if (s.position == 0L && s.length == C.LENGTH_UNSET.toLong() &&
                    disponivel > 2L * ParaleloDataSource.PEDACO && disponivel > length &&
                    MediaHttpBudget.available() > 0) {
                    val teste = fonte.assumir(s, disponivel, atual!!) {
                        !carga.cancelada && rede == redeLivre
                    }
                    if (teste != null) {
                        atual = teste
                        fabricaAberta = fonte
                    }
                }
                ateFim = disponivel <= length""")


def paralelo(codigo):
    # O corpo inicial já detém sua vaga em HttpPreparo. O mesmo executor, a
    # mesma janela, os mesmos pedidos 206 e a mesma reserva limitam os workers.
    codigo = troca(codigo, "        private var nova = true", """        private var nova = true

        internal fun assumir(s: DataSpec, tamanho: Long, inicial: DataSource, valida: () -> Boolean): DataSource? {
            if (props.isNotEmpty() || !valida()) return null
            return ParaleloDataSource(ua, props, medidor = medidor, token = token,
                destinos = destinos, semRange = semRange, canEase = canEase, onOrigin = onOrigin).also {
                it.assumirCorpo(s, tamanho, inicial, valida)
            }
        }""")
    codigo = troca(codigo, "    private var sondaAte = 0L", """    private var sondaAte = 0L

    // Só na simulação. Esta prova é o primeiro worker útil, nunca um HEAD.
    @Volatile private var prova: java.util.concurrent.CompletableFuture<Boolean>? = null
    private var valida: (() -> Boolean)? = null
    private fun assumirCorpo(s: DataSpec, tamanho: Long, inicial: DataSource, vigente: () -> Boolean) {
        val destino = URL(s.uri.toString())
        uri = s.uri
        urlFinal = destino
        total = tamanho
        fim = tamanho
        pos = 0
        janelaLeitura = JanelaProgressiva(conexoes, destino.host)
        exec = Executors.newFixedThreadPool(janelaLeitura!!.capacidade)
        sondaAte = PRIMEIRO.toLong()
        proximoPedido = sondaAte
        anteciparEm = DISPARO.toLong()
        valida = vigente
        prova = java.util.concurrent.CompletableFuture()
        unicaIn = object : InputStream() {
            override fun read(): Int = error("leitura fora do ensaio")
            override fun read(b: ByteArray, off: Int, len: Int) = inicial.read(b, off, len)
            override fun close() = inicial.close()
        }
        unicaOrigem = PassivoMedidor.origemDe(destino)
        transferInitializing(s)
        iniciar(s, unicaOrigem)
    }

    private fun decidirFaixa(p: java.util.concurrent.CompletableFuture<Boolean>) {
        val ok = try { p.get(60, TimeUnit.SECONDS) }
            catch (e: InterruptedException) { Thread.currentThread().interrupt(); throw cancelado(e) }
            catch (e: java.util.concurrent.TimeoutException) { throw IOException("sem resposta da faixa") }
            catch (e: java.util.concurrent.ExecutionException) { throw IOException("faixa inválida", e.cause) }
        conferirCancelamento()
        if (valida?.invoke() == false) throw cancelado()
        if (ok) {
            unicaIn?.close()
            unicaIn = null
            unicaOrigem = null
            encher()
        } else {
            // O servidor ignorou Range. Ficamos na resposta original sem
            // misturar um byte do HTTP 200 de prova, sem pedir de novo.
            exec?.shutdownNow()
            exec = null
            pedidos.clear()
        }
        sondaAte = 0
        prova = null
    }
""")
    codigo = troca(codigo, "                baixar(u,ini,ult)", """                val primeira = prova?.takeIf { ini == PRIMEIRO.toLong() }
                try {
                    baixar(u,ini,ult)
                } catch (erro: Throwable) {
                    primeira?.completeExceptionally(erro)
                    throw erro
                }""")
    codigo = troca(codigo, """                c = conectar(u, ini, ult)
                if (c.responseCode != 206)""", """                val abertura = prova?.takeIf { ini == PRIMEIRO.toLong() && !it.isDone }
                if (valida?.invoke() == false) throw cancelado()
                c = conectar(u, ini, ult)
                if (abertura != null && c.responseCode == 200) {
                    semRange?.visto = true
                    abertura.complete(false)
                    return ByteArray(0)
                }
                if (c.responseCode != 206)""")
    codigo = troca(codigo, "                // Uma faixa seguinte pode redirecionar de novo.", """                if (abertura != null) {
                    conferirCancelamento()
                    if (valida?.invoke() == false) throw cancelado()
                    // Só um 206 com a faixa e o tamanho exatos libera os
                    // outros workers. A resposta original ainda usa uma vaga.
                    encher((janelaLeitura!!.capacidade - 1).coerceAtLeast(1))
                    abertura.complete(true)
                }
                // Uma faixa seguinte pode redirecionar de novo.""")
    codigo = troca(codigo, """        conferirCancelamento()
        unicaIn?.let { inp ->""", """        conferirCancelamento()
        if (valida?.invoke() == false) throw cancelado()
        if (pos == sondaAte) prova?.let { decidirFaixa(it) }
        unicaIn?.let { inp ->""")
    codigo = troca(codigo, """                if (pos == ate) {
                    try { inp.close() }""", """                val consulta = prova
                if (consulta != null) {
                    if (pos >= anteciparEm && pos - n < anteciparEm) {
                        if (MediaHttpBudget.available() == 0) consulta.complete(false)
                        else encher(1)
                    }
                } else if (pos == ate) {
                    try { inp.close() }""")
    codigo = troca(codigo, """        fechado = true
        synchronized(this) {""", """        fechado = true
        prova?.completeExceptionally(cancelado())
        synchronized(this) {""")
    return codigo

def medir(codigo):
    codigo = troca(codigo, "private const val TAXA = 16L * 1024 * 1024", """private const val FIM_LONGO = 10 * 1024 * 1024
private var taxaSerial = 0L
private var taxaRange = 0L
private var condicao = "normal" """.rstrip())
    codigo = troca(codigo, 'val faixa = cab.firstOrNull', 'val solicitada = cab.firstOrNull')
    codigo = troca(codigo, "        val inicio = faixa?.substringBefore", """        val faixa = solicitada.takeUnless { condicao == "semrange" }
        val taxa = if (solicitada == null) taxaSerial else taxaRange
        val inicio = faixa?.substringBefore""")
    codigo = troca(codigo, """        val status = if (faixa == null)""", """        val posicao = if (condicao == "invalido") inicio + 1 else inicio
        val status = if (faixa == null)""")
    codigo = troca(codigo, "bytes $inicio-$fim/$TOTAL", "bytes $posicao-$fim/$TOTAL")
    codigo = troca(codigo, """            saida.write(("HTTP/1.1 $status\\r\\nContent-Length: $comprimento\\r\\nAccept-Ranges: bytes\\r\\n" +""", """
            val cabTamanho = if (condicao == "desconhecido" && faixa == null) "" else "Content-Length: $comprimento\\r\\n"
            saida.write(("HTTP/1.1 $status\\r\\n" + cabTamanho + "Accept-Ranges: bytes\\r\\n" +""")
    codigo = troca(codigo, "                aguardar(t + pedido.enviados * 1_000_000_000 / TAXA)",
                    """                if (condicao == "curto" && faixa != null && pedido.enviados >= PACOTE) return
                aguardar(t + pedido.enviados * 1_000_000_000 / taxa)""")
    codigo = troca(codigo, "    val origem = OrigemPlayer(if (adotar) preparo else rede, CargaPlayer(), true)", """
    val controle = CargaPlayer()
    val origem = OrigemPlayer(if (adotar) preparo else rede, controle, true)""")
    codigo = troca(codigo, "        check(leitor.open(pedido) == TOTAL - pos)", """
        val tamanho = leitor.open(pedido)
        check(tamanho == TOTAL - pos || condicao == "desconhecido" && tamanho == C.LENGTH_UNSET.toLong())""")
    codigo = troca(codigo, '        "continuo" -> BLOCO', '''        "continuo" -> FIM_LONGO
        "controle" -> BLOCO
        "cancelar" -> 160 * 1024
        "cabecalho" -> 64 * 1024 + INDICE''')
    codigo = troca(codigo, "    var prefixo = 0L", """    var prefixo = 0L
    var bloco = 0L
    var getsBloco = -1
    var bytesBloco = -1L""")
    codigo = troca(codigo, """                if (modo == "salto") {
                    leitor.close()""", """                if (modo == "cabecalho") lerAte(64 * 1024)
                if (modo == "salto" || modo == "cabecalho") {
                    leitor.close()""")
    codigo = troca(codigo, """                if (modo == "continuo") {
                    lerAte(PREFIXO)
                    prefixo = System.nanoTime()
                }""", """                if (modo == "continuo" || modo == "controle") {
                    lerAte(PREFIXO)
                    prefixo = System.nanoTime()
                    lerAte(BLOCO)
                    bloco = System.nanoTime()
                    getsBloco = servidor.pedidos.count { it.instante <= bloco }
                    bytesBloco = servidor.pedidos.sumOf { it.enviados }
                }""")
    codigo = troca(codigo, """                if (modo != "continuo")
                    check(leitor.read(ByteArray(1), 0, 1) == C.RESULT_END_OF_INPUT)""", """                if (modo == "salto" || modo == "cabecalho" || modo == "indice")
                    check(leitor.read(ByteArray(1), 0, 1) == C.RESULT_END_OF_INPUT)
                if (modo == "cancelar") {
                    controle.cancelada = true
                    try {
                        leitor.read(ByteArray(1), 0, 1)
                        error("cancelamento ignorado")
                    } catch (_: java.io.InterruptedIOException) { /* esperado */ }
                }""")
    codigo = troca(codigo, "            check(preparo.adotar())", """            if (condicao == "rede") redeLivre++
            check(preparo.adotar())""")
    codigo = troca(codigo, """                modo == "salto" && i >= 8 -> indice + i - 8""", """                modo == "salto" && i >= 8 -> indice + i - 8
                modo == "cabecalho" && i >= 65_536 -> indice + i - 65_536""")
    codigo = troca(codigo, """        enviados, pedidos.size, pedidos.sumOf { it.enviados }, erro.ifEmpty""", """        enviados, pedidos.size, pedidos.sumOf { it.enviados }, desdeClique(bloco), getsBloco, bytesBloco,
        MediaHttpBudget.active(), erro.ifEmpty""")
    codigo = troca(codigo, "        val (modo, atraso, tipo) = linha.split(' ')", """        val campos = linha.split(' ')
        val (modo, atraso, tipo) = campos
        taxaSerial = campos[3].toLong() * 1024
        taxaRange = campos[4].toLong() * 1024
        condicao = campos[5]""")
    return codigo


if __name__ == "__main__":
    d = Path(sys.argv[1]).resolve()
    if (d / "android").exists() or (d / "J").is_symlink():
        raise ValueError("Use o diretório temporário de preparação")
    for nome, funcao, sha in (
        ("J/OrigemPlayer.kt", leitor, "f10a6caff9b4ddd8acdaba9e39b56163d1dc04fb8a6fec9681ac7860fb957f7c"),
        ("J/ParaleloDataSource.kt", paralelo, "cdf8a2f4cfba3d25a4b629185ff4995b3cc19cdbcd864c5cbb9b32d1f8a37094"),
        ("Medir.kt", medir, "9225a7d672eec360ab182e7fe1660762d182af74002f2a16aa3c784d5841f3ce"),
    ):
        alvo = d / nome
        if alvo.is_symlink() or alvo.resolve().parent not in (d, d / "J"):
            raise ValueError("Arquivo fora do ensaio")
        alvo.write_text(funcao(origem(alvo, sha)))
