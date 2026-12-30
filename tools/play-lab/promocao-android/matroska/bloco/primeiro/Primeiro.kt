package space.nuvio.nativelegacy

import java.io.EOFException
import java.io.IOException
import java.io.InputStream
import java.util.concurrent.TimeUnit
import java.util.concurrent.TimeoutException

/** Restrito ao primeiro bloco do pool. O último passo só sai no Future. */
internal class Parte(val inicio: Long, private val tamanho: Int, private val identidade: Identidade) {
    private val trava = Object()
    private val passo = 256 shl 10
    private val compararAte = 64 shl 10
    private var publicado = 0
    private var terminou = false
    private var dados: ByteArray? = null
    init { check(tamanho == 4 shl 20 && compararAte <= passo) }
    fun temPrefixo() = publicado > 0

    fun concluir() = synchronized(trava) {
        terminou = true
        trava.notifyAll()
    }

    // Um único produtor avança a fronteira. A cauda ainda não publicada é
    // livre para staging, inclusive com uma tentativa anterior interrompida.
    private fun publicar(ate: Int) = synchronized(trava) {
        if (terminou || ate <= publicado || ate > tamanho - passo) throw Incompativel()
        publicado = ate
        Cpu.avisos++
        trava.notifyAll()
    }

    // Nenhuma tentativa escreve no intervalo que já ficou visível. Se o corpo
    // anterior veio curto, o mesmo Range precisa trazer os mesmos bytes após a
    // confirmação dos cabeçalhos e ANTES de tornar o novo sufixo visível.
    fun carregar(inp: InputStream, verificar: () -> Unit, medir: (Int) -> Unit): ByteArray {
        val a = dados ?: Cpu.vetor(tamanho).also { dados = it; Cpu.vetoresPrimeiro++ }
        val conferir = publicado
        if (conferir > 0) Cpu.repeticoes++
        var de = 0
        val apoio = tamanho - compararAte
        fun ler(pos: Int, n: Int): Int {
            verificar()
            val lidos = inp.read(a, pos, minOf(65_536, n))
            verificar()
            if (lidos < 0) throw EOFException("corpo curto")
            if (lidos == 0) throw IOException("sem progresso")
            medir(lidos)
            return lidos
        }
        while (de < conferir) {
            val n = ler(apoio, minOf(compararAte, conferir - de))
            for (i in 0 until n) {
                if (a[de+i] != a[apoio+i]) identidade.confirmar(false)
            }
            de += n
            Cpu.comparados += n
            PontosDeTeste.comparou?.countDown()
        }
        var proximo = conferir + passo
        while (de < tamanho) {
            de += ler(de, tamanho - de)
            if (de >= proximo && proximo < tamanho) {
                publicar(proximo)
                proximo += passo
            }
        }
        return a
    }

    // O leitor volta ao monitor só ao consumir toda a janela liberada. O
    // próprio buf do leitor referencia o vetor, limitado à fronteira aceita.
    fun aguardar(pos: Long, limite: Long): Int = synchronized(trava) {
        if (pos < inicio || pos - inicio >= tamanho) throw Incompativel()
        while (!terminou && pos - inicio >= publicado) {
            val restante = limite - System.nanoTime()
            if (restante <= 0L) throw TimeoutException()
            PontosDeTeste.esperando(pos)
            Cpu.esperas++
            TimeUnit.NANOSECONDS.timedWait(trava, restante)
        }
        if (terminou) 0 else publicado
    }

    fun vetor(): ByteArray = dados ?: throw Incompativel()
}
