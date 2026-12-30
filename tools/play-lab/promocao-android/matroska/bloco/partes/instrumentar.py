"""Apenas a cópia temporária. Mantém o tamanho e o número de operações do leitor."""
from hashlib import sha256
from pathlib import Path

assert Path("revisao.txt").read_text().strip() == "4dfdf63fb9905c58faaaee0507b4934dda975091"


def adaptar(nome, digest, trocas):
    p = Path(nome)
    assert not p.is_symlink() and sha256(p.read_bytes()).hexdigest() == digest, nome
    dados = p.read_text()
    for antes, depois in trocas:
        if isinstance(antes, tuple):
            ini, fim = antes
            antes = dados[dados.index(ini):dados.index(fim, dados.index(ini))]
        assert dados.count(antes) == 1, (nome, antes)
        dados = dados.replace(antes, depois)
    p.write_text(dados)


adaptar("R/ParaleloDataSource.kt", "e6b95a223d176b04ddb48bd2f2296c87a8e9dac2eb3109d6856bb941337197e6", [
    ("ParaleloDataSource(ua, props, pedaco = Observador.pedaco, medidor = medidor,",
     "ParaleloDataSource(ua, props, medidor = medidor,"),
    ("    private var original: ByteArray? = null", """    internal val sessaoDePartes = SessaoDePartes()
    private var original: ByteArray? = null"""),
    ("    private var proximoPedido = 0L", """    private var proximoPedido = 0L
    private val partes = java.util.concurrent.ConcurrentHashMap<Long, Parte>()
    private var parcial: Parte? = null
    @Volatile private var identidade: Identidade? = null"""),
    ("        if (fechado || Thread.currentThread().isInterrupted) throw cancelado()",
     """        if (fechado || Thread.currentThread().isInterrupted) throw cancelado()
        identidade?.confirmar()"""),
    ("                if (loc.isNullOrEmpty()) throw IOException",
     """                // Recuse redirecionamento após fixar a origem, antes de seguir Location.
                identidade?.confirmar(false)
                if (loc.isNullOrEmpty()) throw IOException"""),
    ("                erro = e\n                // SocketTimeoutException",
     "                erro = e\n                if (e is Incompativel) throw e\n                // SocketTimeoutException"),
    ("            MediaHttpBudget.atendeu(u)\n",
     """            MediaHttpBudget.atendeu(u)
            if (code in 200..299) {
                try { identidade?.conferirTag(c) }
                catch (e: Incompativel) { desconectar(c); throw e }
            }
"""),
    ("        exec = Executors.newFixedThreadPool(capacidade)\n",
     """        exec = Executors.newFixedThreadPool(capacidade)
        if (PontosDeTeste.registrar) PontosDeTeste.executores.add(exec!!)
"""),
    ("        val conhecido = consulta?.tamanho ?: -1L",
     """        val conhecido = consulta?.tamanho ?: -1L
        val simples = !singleConnection && pedaco == PEDACO && props.isEmpty() && consulta?.destino == null
        val sessao = if (Observador.variar) destinos?.sessaoDePartes else null
        identidade = sessao?.antes(dataSpec, simples)"""),
    ("        if(AudioFeedDiagnostics.enabled) {",
     """        identidade = sessao?.depois(dataSpec, simples, c, total, fimSonda)
        if(AudioFeedDiagnostics.enabled) {"""),
    ("                unicaCon = uc\n", """                unicaCon = uc
                // Uma segunda resposta serial também pertence ao mesmo recurso.
                if (uc !== c && identidade != null) {
                    val ate = fimDaFaixa(uc, pos, pos + janela - 1, total)
                    identidade?.validar(uc, total, ate - pos)
                }
"""),
    ("    private fun lerTudo(c: HttpURLConnection, limite: Long = -1L): ByteArray {",
     "    private fun lerTudo(c: HttpURLConnection, limite: Long = -1L, parte: Parte? = null): ByteArray {"),
    ("                Estat.bytes.addAndGet(n.toLong())\n            })",
     """                Estat.bytes.addAndGet(n.toLong())
                parte?.avancar(n)
            }, { tamanho -> ByteArray(tamanho).also { parte?.anexar(it) } })"""),
    ("            pedidos[ini] = ex.submit<ByteArray> {\n                baixar(u,ini,ult)\n            }",
     """            val parte = if (identidade != null && janelaLeitura != null && ult - ini + 1 == PEDACO.toLong())
                Parte(ini, PEDACO).also { partes[ini] = it } else null
            pedidos[ini] = ex.submit<ByteArray> {
                try { baixar(u, ini, ult, parte) } finally { parte?.concluir() }
            }"""),
    ("    private fun baixar(u: URL, ini: Long, ult: Long): ByteArray {",
     "    private fun baixar(u: URL, ini: Long, ult: Long, parte: Parte?): ByteArray {"),
    ("                val d = lerTudo(c, ult - ini + 1)",
     """                identidade?.validar(c, total, ult - ini + 1)
                val d = lerTudo(c, ult - ini + 1, parte)"""),
    ("                ultimoErro = e\n                if (foiCancelado(e)) throw cancelado(e)",
     """                ultimoErro = e
                if (foiCancelado(e)) throw cancelado(e)
                // Falhar fechado, sem reutilizar nem misturar um prefixo já publicado.
                if (e is Incompativel || parte?.publicou() == true) throw FalhaDownloadParalelo(e)"""),
    (("            val f = pedidos[pos]", "        val off = (pos - bufIni)"),
     """            val anterior = parcial
            val ini = anterior?.inicio ?: pos
            val f = pedidos[ini] ?: run { encher(); pedidos[ini] }
                ?: throw IOException("pedaco ausente")
            val parte = anterior ?: partes[ini]
            val espera = if (anterior != null) Observador.esperas.last() else {
                janelaLeitura?.let { janela ->
                    val pronto = f.isDone
                    janela.consumir(pronto, pronto && canEase?.invoke() == true)
                    if (!pronto) encher()
                }
                Observador.contato(ini, f.isDone)
            }
            val agora = System.nanoTime()
            val limite = espera.inicio + TimeUnit.SECONDS.toNanos(60)
            b = try {
                if (parte != null && !f.isDone) {
                    val n = parte.copiar(pos, buffer, offset, length, limite)
                    if (n > 0) {
                        conferirCancelamento()
                        parcial = parte
                        buf = null
                        pos += n
                        espera.entregar(n)
                        bytesTransferred(n)
                        return n
                    }
                }
                f.get(maxOf(0L, limite - System.nanoTime()), TimeUnit.NANOSECONDS)
            } catch (e: java.util.concurrent.ExecutionException) {
                throw (e.cause as? IOException) ?: IOException(e.cause)
            } catch (e: java.util.concurrent.TimeoutException) {
                throw IOException("pedaco demorou mais de 60 s")
            } catch (e: InterruptedException) {
                Thread.currentThread().interrupt()
                throw cancelado(e)
            } catch (e: java.util.concurrent.CancellationException) {
                throw cancelado(e)
            } finally {
                espera.medir(agora, System.nanoTime())
            }
            conferirCancelamento()
            parcial = null
            partes.remove(ini)
            pedidos.remove(ini)
            buf = b
            bufIni = ini
            encher()
        }
"""),
    ("            pedidos.clear()\n", """            pedidos.clear()
            for (parte in partes.values) parte.concluir()
            partes.clear()
            parcial = null
"""),
])

adaptar("MedirBloco.kt", "2c2597b4a04190d4d52c55ca933cc1a0adbf653efc8cc0c6babea4d6efea9ea1", [
    ("    var fim = 0L\n}", """    var fim = 0L
    var totalNs = 0L
    var maiorNs = 0L
    var leituras = 0
    var prefixo = 0
    fun medir(de: Long, ate: Long) {
        if (fim == 0L) fim = ate
        totalNs += ate - de
        maiorNs = maxOf(maiorNs, ate - de)
    }
    fun entregar(n: Int) {
        leituras++
        prefixo += n
    }
}"""),
    ("    var pedaco = 4 shl 20", "    val pedaco = 4 shl 20\n    var variar = false"),
    ('        check(b in listOf("4", "2", "1"))\n        pedaco = b.toInt() shl 20',
     '        check(b in listOf("N", "C"))\n        variar = b == "C"'),
    ("if (it.pronta) 1 else 0)\n", """if (it.pronta) 1 else 0,
            it.totalNs, it.maiorNs, it.leituras, it.prefixo)
"""),
    ("ex.retornoPrimeiro - ex.inicio, ex.retorno128 - ex.inicio",
     """ex.retornoPrimeiro - ex.inicio, ex.retorno128 - ex.inicio,
            Observador.esperas.sumOf { it.prefixo }, Observador.esperas.sumOf { it.leituras },
            Observador.esperas.sumOf { it.totalNs }, Observador.esperas.maxOf { it.maiorNs }"""),
])

adaptar("ServidorBloco.kt", "4be39abd07b4c97d958bf4ae115ad92329e58cee9b7fb6319d8f1716a935581c", [
    ('"Content-Type: video/x-matroska', r'"ETag: \"fixture-v1\"\r\nContent-Type: video/x-matroska'),
])

adaptar("executar.sh", "2402485fa8b2118b613fd8b433ee6ee7738e2a009059e17832eb7d30ce7042c5", [
    ("    preparar)\n", "    preparar|compilar)\n"),
    ("        if [[ ! -e source.mkv ]]; then bash gerar.sh; fi\n        nice -n 12 python3 -B remux.py\n        nice -n 12 python3 -B referencia.py",
     """        if [[ "$1" == preparar ]]; then
            if [[ ! -e source.mkv ]]; then bash gerar.sh; fi
            nice -n 12 python3 -B remux.py
            nice -n 12 python3 -B referencia.py
        fi"""),
    ("ServidorBloco.kt MedirBloco.kt Janelas.kt", "ServidorBloco.kt MedirBloco.kt Partes.kt Defesas.kt"),
    (("    janelas.csv)", "    *)\n        echo"),
     """    defesas.csv)
        set -o noclobber
        nice -n 12 java -Djava.net.preferIPv4Stack=true -XX:ActiveProcessorCount=1 \\
            -XX:+UseSerialGC -XX:TieredStopAtLevel=1 -Xms96m -Xmx512m -cp "$CLASSPATH_LAB" \\
            space.nuvio.nativelegacy.DefesasKt > defesas.csv
        python3 -S -B medicoes.py defesas.csv ;;
    regular.csv|alta.csv|controles.csv|--verificar|--verificar-alta)
        nice -n 12 python3 -S -B execucao.py "$1"
        if [[ "$1" == *.csv ]]; then python3 -S -B medicoes.py "$1"; fi ;;
"""),
    ("| janelas.csv |", "| defesas.csv |"),
])
