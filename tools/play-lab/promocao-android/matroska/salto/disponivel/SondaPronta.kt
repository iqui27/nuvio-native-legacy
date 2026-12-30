package space.nuvio.nativelegacy

import java.io.IOException
import java.io.InputStream

/** Só pode observar a faixa que a reprodução já abriu. Nunca abre uma conexão. */
internal class SondaPronta(private val lado: String) {
    private var inicio = 0L
    private var esperados = 0
    private var disponiveis = -1
    private var copiados = 0
    private var janela = -1L
    private var consulta = -1L
    private var corpo: InputStream? = null

    fun iniciar(entrada: InputStream, n: Int) {
        check(esperados == 0 && n in 1..1_048_576 && lado == "V")
        inicio = System.nanoTime()
        corpo = entrada
        esperados = n
    }

    fun pronta(): Boolean {
        val entrada = corpo ?: return false
        val t = System.nanoTime()
        janela = t - inicio
        disponiveis = try { entrada.available() } catch (_: IOException) { -1 }
        consulta = System.nanoTime() - t
        return disponiveis >= esperados
    }

    fun descartar() { corpo = null }
    fun verificar() = check(corpo == null)
    fun csv() = listOf(esperados, disponiveis, copiados, janela, consulta).joinToString(",")
}
