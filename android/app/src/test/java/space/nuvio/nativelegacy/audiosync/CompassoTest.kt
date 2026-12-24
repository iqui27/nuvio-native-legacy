package space.nuvio.nativelegacy.audiosync

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class CompassoTest {
    private var agora = 1_000L
    private var descansos = 0
    private var maior = 0L

    /** Reads [segundos] of 32 ms samples, each costing [custoMs]. */
    private fun ler(c: Compasso, segundos: Int, custoMs: Long) {
        c.trecho()
        for (i in 0 until segundos * 1000 / 32) {
            val ms = c.passo(i * 32_000L)
            if (ms > 0) { descansos++; maior = maxOf(maior, ms) }
            agora += custoMs
        }
    }
    private fun novo(alvoMs: Long, atrasoMs: Long = 0L) = Compasso(alvoMs, { agora }, { agora += it + atrasoMs })

    @Test fun espalhaALeituraNoPrazo() {
        val ini = agora
        val c = novo(130_000L)
        c.planejar(260_000_000L)
        agora += 17_000L                 // both files opening
        for (s in listOf(40, 60, 160)) ler(c, s, 6L)
        val total = agora - ini
        assertTrue("$total ms", total in 120_000L..131_000L)
        assertTrue("never one long stop: $maior ms", maior < 60L)
    }

    @Test fun oAcordarAtrasadoNaoEstouraOPrazo() {
        val ini = agora
        val c = novo(130_000L, 40L)
        c.planejar(260_000_000L)
        agora += 17_000L
        for (s in listOf(40, 60, 160)) ler(c, s, 6L)
        assertTrue("${agora - ini} ms", agora - ini < 133_000L)
    }

    @Test fun redeLentaNaoGanhaDescanso() {
        val c = novo(130_000L)
        c.planejar(260_000_000L)
        agora += 17_000L
        ler(c, 40, 40L)                  // slower than real time
        assertEquals(0, descansos)
    }

    @Test fun depoisDoPrazoNaoDescansa() {
        val c = novo(10_000L)
        c.planejar(260_000_000L)
        agora += 10_000L
        ler(c, 60, 1L)
        assertEquals(0, descansos)
    }

    @Test fun oSaltoEntreTrechosNaoContaComoLeitura() {
        val c = novo(130_000L)
        c.planejar(100_000_000L)
        assertEquals(0L, c.passo(500_000_000L))
        c.trecho()
        assertEquals("another stretch starts over", 0L, c.passo(0L))
        assertEquals("a repeated time costs nothing", 0L, c.passo(0L))
    }
}
