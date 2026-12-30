package space.nuvio.nativelegacy

import java.io.IOException
import java.io.InputStream

/**
 * Protótipo JVM. Um leitor exclusivo da sonda enquanto o extrator está em Cues.
 * Não chama a API do pool, não solicita faixas e nunca espera bytes no fio do extrator.
 */
internal class SondaPronta(private val lado: String) {
    private var inicio = 0L
    private var esperados = 0
    private var disponiveis = -1
    private var janela = -1L
    private var consulta = -1L
    private var parada = 0L
    private var substituir: ((ByteArray) -> Unit)? = null
    private var auxiliar: Thread? = null
    private var dados: ByteArray? = null
    @Volatile private var parar = false
    @Volatile private var copiados = 0
    @Volatile private var prontaEm = 0L
    @Volatile private var fim = 0L
    @Volatile private var falha: Throwable? = null
    @Volatile private var erro = 0

    fun iniciar(entrada: InputStream, n: Int, aplicar: (ByteArray) -> Unit) {
        check(esperados == 0 && n in 1..1_048_576 && lado == "D")
        inicio = System.nanoTime()
        esperados = n
        substituir = aplicar
        auxiliar = Thread({
            try {
                if (parar) return@Thread
                val copia = ByteArray(n)
                while (!parar && copiados < n) {
                    val disponivel = entrada.available()
                    if (disponivel <= 0) {
                        // O observador, e só ele, aguarda a janela de transporte.
                        Thread.sleep(1)
                        continue
                    }
                    val tamanho = minOf(disponivel, 16_384, n - copiados)
                    if (parar) break
                    val lidos = entrada.read(copia, copiados, tamanho)
                    if (lidos <= 0) {
                        erro = 1
                        break
                    }
                    copiados += lidos
                }
                if (copiados == n && !parar) {
                    dados = copia
                    // Publicação volátil apenas depois da última cópia.
                    prontaEm = System.nanoTime()
                }
            } catch (e: InterruptedException) {
                if (!parar) falha = e
            } catch (_: IOException) {
                if (!parar) erro = 2
            } catch (e: Throwable) {
                falha = e
            } finally {
                fim = System.nanoTime()
            }
        }, "sonda-local").apply { isDaemon = true; start() }
    }

    fun pronta(): Boolean {
        if (esperados == 0) return false
        val agora = System.nanoTime()
        janela = agora - inicio
        // Se o último pacote chegar depois deste instante, a janela já fechou.
        val publicada = prontaEm
        disponiveis = copiados
        val usar = publicada != 0L && publicada <= agora && disponiveis == esperados
        if (usar) substituir!!.invoke(dados!!)
        descartar()
        consulta = System.nanoTime() - agora
        return usar
    }

    fun descartar() {
        if (parar || auxiliar == null) return
        parada = System.nanoTime()
        parar = true
        auxiliar?.interrupt()
        substituir = null
    }

    // Só após fechar o servidor e terminar todas as medições da sessão.
    fun verificar() {
        auxiliar?.let {
            it.join(3000)
            check(parar && !it.isAlive && fim >= inicio)
            check(copiados in 0..esperados)
        }
        falha?.let { throw it }
        dados = null
        check(substituir == null)
    }

    fun csv() = listOf(esperados, disponiveis, copiados, janela, consulta,
        if (prontaEm == 0L) -1L else prontaEm - inicio,
        if (parada == 0L) -1L else maxOf(0L, fim - parada),
        erro).joinToString(",")
}
