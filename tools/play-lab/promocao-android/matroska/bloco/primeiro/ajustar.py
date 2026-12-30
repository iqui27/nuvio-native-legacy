"""Montar N/L apenas sobre uma cópia conferida da bancada partes/."""
import hashlib
from pathlib import Path


def alterar(nome, sha, edicoes):
    f = Path(nome)
    assert hashlib.sha256(f.read_bytes()).hexdigest() == sha, nome
    s = f.read_text()
    for de, para in edicoes:
        if isinstance(de, tuple):
            i, j = de
            ini = s.index(i)
            de = s[ini:s.index(j, ini) if j else len(s)]
        assert s.count(de) == 1, (nome, de, s.count(de))
        s = s.replace(de, para)
    f.write_text(s)


alterar("Partes.kt", "0aeba82cd42673c146f2f0e6f88f12dac445a6e734498cff5fc14bd2263186bd", [
    (("        private fun HttpURLConnection.valores(", "        private fun forte("),
     """        // Não construir mapas e listas por cabeçalho no caminho comum.
        private fun HttpURLConnection.valores(nome: String): List<String> {
            var vistos: List<String>? = null
            for ((chave, itens) in headerFields) {
                if (chave == null || !chave.equals(nome, true)) continue
                val anteriores = vistos
                vistos = if (anteriores == null) itens else anteriores + itens
            }
            return vistos ?: emptyList()
        }

"""),
    ("    @Volatile private var invalidada = false", """    @Volatile private var invalidada = false
    val primeira = java.util.concurrent.atomic.AtomicBoolean(true)"""),
    (("/**\n * Um produtor", None), ""),
])
alterar("R/ParaleloDataSource.kt", "662573ee2fdbade8b82bc7230084ea3685cbfb5bcd69f53b325dbc57b8eb4398", [
    ("    private val partes = java.util.concurrent.ConcurrentHashMap<Long, Parte>()",
     """    @Volatile private var primeiro: Parte? = null
    private var janelaAte = 0L"""),
    ("exec = Executors.newFixedThreadPool(capacidade)", "exec = Executors.newFixedThreadPool(capacidade, Cpu.fabrica())"),
    (("            ProgressiveBodyReader.read(inp", "        }\n    }"),
     """            val registrar: (Int) -> Unit = { n ->
                medidor?.bytes(token, origem, n)
                Estat.bytes.addAndGet(n.toLong())
            }
            if (parte != null) parte.carregar(inp, ::conferirCancelamento, registrar)
            else ProgressiveBodyReader.read(inp, esperado, limite, pedaco, ::conferirCancelamento,
                registrar, Cpu::vetor)
"""),
    (("            val parte = if (identidade", "            pedidos[ini] = ex.submit"),
     """            val id = identidade
            val parte = if (id != null && janelaLeitura != null && ini == sondaAte &&
                ult - ini + 1 == PEDACO.toLong() && id.primeira.compareAndSet(true, false)) {
                Parte(ini, PEDACO, id).also { primeiro = it }
            } else null
"""),
    ("            proximoPedido = ult + 1\n", """            Cpu.enfileirar(pedidos.size, buf != null && parcial == null)
            proximoPedido = ult + 1
"""),
    (("                if (c.responseCode != 206) throw IOException", "                // Uma faixa seguinte"),
     """                try {
                    if (c.responseCode != 206) throw IOException("status incompatível")
                    if (total > 0 && fimDaFaixa(c, ini, ult, total) != ult + 1)
                        throw IOException("Content-Range curto")
                } catch (e: IOException) {
                    if (parte?.temPrefixo() == true && c.responseCode !in HTTP_TRANSITORIO)
                        identidade?.confirmar(false)
                    throw e
                }
"""),
    (("                // Falhar fechado", "            } finally {"),
     """                if (e is Incompativel) throw FalhaDownloadParalelo(e)
"""),
    ("        if (length == 0) return 0\n", """        Cpu.leituras++
        if (length == 0) return 0
"""),
    ("        fechado = false\n", """        janelaAte = 0L
        fechado = false
"""),
    ("        if (b == null || pos >= bufIni + b.size) {",
     "        if (b == null || pos >= bufIni + b.size || (janelaAte > 0L && pos >= janelaAte)) {"),
    ("            val parte = anterior ?: partes[ini]",
     "            val parte = anterior ?: primeiro?.takeIf { it.inicio == ini }"),
    (("            b = try {\n                if (parte != null", "            } catch (e: java.util.concurrent.ExecutionException)"),
     """            var disponivel = 0
            b = try {
                if (parte != null && !f.isDone) disponivel = parte.aguardar(pos, limite)
                if (disponivel > 0) parte!!.vetor()
                else f.get(maxOf(0L, limite - System.nanoTime()), TimeUnit.NANOSECONDS)
"""),
    (("            parcial = null\n            partes.remove(ini)", "        val off = (pos - bufIni)"),
     """            if (disponivel > 0) {
                synchronized(this) {
                    conferirCancelamento()
                    parcial = parte
                    janelaAte = ini + disponivel
                    buf = b
                    bufIni = ini
                }
                Cpu.entregas++
            } else {
                buf = b
                bufIni = ini
                janelaAte = 0L
                parcial = null
                if (parte != null) primeiro = null
                pedidos.remove(ini)
                encher()
            }
        }
"""),
    ("        val n = minOf(length, b!!.size - off)", """        val janela = janelaAte
        val ate = if (janela == 0L) b!!.size else (janela - bufIni).toInt()
        val n = minOf(length, ate - off)
        if (janela > 0L) conferirCancelamento()"""),
    ("        System.arraycopy(b, off, buffer, offset, n)", """        System.arraycopy(b!!, off, buffer, offset, n)
        if (janela > 0L) {
            conferirCancelamento()
            Observador.esperas.last().entregar(n)
        }"""),
    ("            for (parte in partes.values) parte.concluir()\n            partes.clear()",
     "            primeiro?.concluir()\n            primeiro = null"),
])
alterar("MedirBloco.kt", "34a5cc1f29377d50f0322b9159dc5de538e1c6a0ef6762198156d9cbad27a0ef", [
    ('        check(b in listOf("N", "C"))\n        variar = b == "C"',
     '        check(b in listOf("N", "L"))\n        Cpu.iniciar()\n        variar = b == "L"'),
    ("        try { ex.ler(fonte, servidor.uri, Midia.total, Midia.cues) }",
     "        try { Cpu.medir(true) { ex.ler(fonte, servidor.uri, Midia.total, Midia.cues) } }"),
    ("    val fim = System.nanoTime()\n", "    val fim = System.nanoTime()\n    Cpu.concluir()\n"),
    ('        ).joinToString(",")', '        ).plus(Cpu.colunas()).joinToString(",")'),
])
alterar("executar.sh", "e9f0cea73b91b72cc965f9649136dd34461f11da615b3065f74a6fd5f7a092c9", [
    ("Partes.kt Defesas.kt", "Partes.kt Defesas.kt Primeiro.kt Cpu.kt"),
    ("python3 -S -B medicoes.py defesas.csv", "python3 -S -B serie_l.py defesas.csv"),
    ('python3 -S -B execucao.py "$1"', 'python3 -S -B serie_l.py --medir "$1"'),
    ('python3 -S -B medicoes.py "$1"', 'python3 -S -B serie_l.py "$1"'),
])

alterar("Defesas.kt", "21b48c82f91ba640332609b9218768eef5b4d5bd12a213e85a3a261d48f77a01", [
    ("private const val P = 1 shl 16", """private const val P = 1 shl 18
private val recuperaveis = setOf("metade", "recupera", "recupera_3", "avanca_3", "tardio", "retorno_503")
private val rejeitarDepois = setOf("truncada", "sempre_curto", "divergiu", "retorno_200",
    "retorno_302", "retorno_offset")
private val antes = setOf("interromper_antes", "cancelar_subpasso")"""),
    ('private val bloqueio = setOf(', 'private val bloqueio = setOf("cancelar_replay", "cancelar_subpasso", '),
    ('private val regulares = setOf(', 'private val regulares = recuperaveis + setOf('),
    ('    var alvo = -1L', '    var alvo = -1L\n    var comparou: CountDownLatch? = null'),
    ('    val corpoPendente = CountDownLatch(1)', '    val corpoPendente = CountDownLatch(1)\n    val leuPasso = CountDownLatch(1)'),
    ('            primeiro -> caso', """            primeiro && vez > 1 && caso == "retorno_200" -> "inteira200"
            primeiro && vez > 1 && caso == "retorno_302" -> "redirecionou"
            primeiro && vez > 1 && caso == "retorno_offset" -> "offset"
            primeiro -> caso"""),
    ('prefixo de 64 KiB', 'prefixo de 256 KiB'),
    ('        if (teste == "redirecionou") {', r'''        if (teste == "retorno_503" && vez == 2) {
            saida.write("HTTP/1.1 503 Service Unavailable\r\nContent-Length: 0\r\nConnection: close\r\n\r\n".toByteArray())
            return
        }
        if (teste == "redirecionou") {'''),
    ('        val vez = if (primeiro) alvo.incrementAndGet() else 0', """        if (primeiro) check(fim - inicio + 1 == 4L * M)
        val vez = if (primeiro) alvo.incrementAndGet() else 0"""),
    ('        var enviados = 0L', """        if (primeiro && (teste in recuperaveis || teste in rejeitarDepois ||
                        teste in setOf("cancelar_subpasso", "cancelar_replay"))) {
            if (vez == 1) {
                val n = when (teste) {
                    "metade" -> P/2
                    "tardio" -> 4*M - 1
                    "cancelar_subpasso" -> P-1
                    else -> P
                }
                Midia.escrever(s, inicio, n)
                if (teste == "cancelar_subpasso") {
                    corpoPendente.countDown()
                    check(continuar.await(6, TimeUnit.SECONDS))
                } else if (n == P) check(leuPasso.await(6, TimeUnit.SECONDS))
                return
            }
            if (teste == "divergiu") {
                // Mesma ETag, um byte incorreto no fim do prefixo.
                Midia.escrever(s, inicio, P-1)
                java.io.RandomAccessFile("final.mkv", "r").use { f ->
                    f.seek(inicio + P-1)
                    saida.write(f.readUnsignedByte() xor 1)
                }
                return
            }
            if (teste == "cancelar_replay") {
                Midia.escrever(s, inicio, P/2)
                corpoPendente.countDown()
                check(continuar.await(6, TimeUnit.SECONDS))
                return
            }
            if (teste == "sempre_curto" || (vez == 2 && teste in setOf("recupera_3", "avanca_3"))) {
                Midia.escrever(s, inicio, when (teste) {
                    "avanca_3" -> 2*P
                    "recupera_3" -> P + 12_345
                    else -> P
                })
                return
            }
        }
        var enviados = 0L"""),
    ('"inteiro", "curta", "retry_antes", "truncada", "mudou_seguinte"',
     '"inteiro", "curta", "retry_antes", "mudou_seguinte"'),
    ('            if (teste == "truncada") return\n', ''),
    ('    Observador.reiniciar("C")', '    Observador.reiniciar("L")'),
    ('        in mudaPedido -> 4', '        in recuperaveis -> sonda + 4*M + 32_768\n        in mudaPedido -> 4'),
    ('    PontosDeTeste.alvo = if (caso == "interromper_antes")',
     """    PontosDeTeste.comparou = if (caso == "cancelar_replay") CountDownLatch(1) else null
    PontosDeTeste.alvo = if (caso in antes)"""),
    ('                if (lidos == sonda + P && caso !in bloqueio) servidor.continuar.countDown()',
     """                if (lidos == sonda + P) {
                    servidor.leuPasso.countDown()
                    if (caso !in bloqueio) servidor.continuar.countDown()
                }"""),
    ('                val antes = System.nanoTime()', """                if (caso == "cancelar_replay")
                    check(PontosDeTeste.comparou!!.await(5, TimeUnit.SECONDS))
                val antes = System.nanoTime()"""),
    ('    val erro = problema.get()', """    Cpu.concluir()
    check(Cpu.avisos in 0..15 && Cpu.entregas in 0..Cpu.avisos && Cpu.vetoresPrimeiro in 0..1)
    val erro = problema.get()"""),
    ('            if (caso in setOf("sem_etag", "fraca")) check(passos == 0) else check(passos >= P)',
     """            if (caso in setOf("sem_etag", "fraca")) check(passos == 0)
            else if (caso != "metade") check(passos >= P)
            if (caso in recuperaveis) check(Cpu.vetoresPrimeiro == 1)
            if (caso in recuperaveis || caso == "inteiro") check(Cpu.avisos == 15)"""),
    ('            check(erro is InterruptedIOException && tempoCancelamento > 0L && servidor.alvo.get() == 1)',
     """            check(erro is InterruptedIOException && tempoCancelamento > 0L)
            check(servidor.alvo.get() == if (caso == "cancelar_replay") 2 else 1)"""),
    ('            val esperado = if (caso == "interromper_antes") 0 else P',
     '            val esperado = if (caso in antes) 0 else P'),
    ('        "truncada" -> {\n            check(erro is IOException && lidos == sonda + P && passos == P && servidor.alvo.get() == 1)',
     """        in rejeitarDepois -> {
            check(erro is IOException && lidos == sonda + P && passos == P)
            check(servidor.alvo.get() == if (caso == "sempre_curto") 3 else 2)"""),
    ('tempoCancelamento, esperaFechamento, PontosDeTeste.executores.size).joinToString(",")',
     """tempoCancelamento, esperaFechamento, PontosDeTeste.executores.size,
        Cpu.avisos, Cpu.entregas, Cpu.esperas, Cpu.repeticoes, Cpu.comparados, Cpu.vetoresPrimeiro).joinToString(",")"""),
    ('        "fraca_depois", "com_icy", "duplicou_faixa", "mudou_seguinte")',
     """        "fraca_depois", "com_icy", "duplicou_faixa", "mudou_seguinte",
        "metade", "recupera", "recupera_3", "avanca_3", "tardio", "sempre_curto", "divergiu",
        "retorno_200", "retorno_302", "retorno_offset", "cancelar_replay", "cancelar_subpasso", "retorno_503")"""),
    ('espera_fechamento_ns,executores")',
     'espera_fechamento_ns,executores,avisos,entregas,dormidas,repeticoes,comparados,vetores_primeiro")'),
])
