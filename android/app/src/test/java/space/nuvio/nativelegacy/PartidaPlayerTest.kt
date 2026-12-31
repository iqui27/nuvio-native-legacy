package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class PartidaPlayerTest {
    private val origem = "https://media.example"

    private fun nova(p20: Int = 40_000) = PartidaPlayer(7, 10_000) { rede, host ->
        assertEquals(7L, rede)
        assertEquals(origem, host)
        p20
    }.also { it.resposta(origem, 1000) }

    private fun PartidaPlayer.pode(agora: Long = 2000, rede: Long = 7, incidente: Long = -1,
                                  buffer: Long = 1_500_000, tocando: Boolean = true,
                                  recuperando: Boolean = false, aoVivo: Boolean = false,
                                  velocidade: Float = 1f) =
        antecipar(rede, agora, incidente, buffer, tocando, recuperando, aoVivo, velocidade)

    @Test fun vetoDeRede() {
        assertEquals(7L, PartidaPlayer.redeLivre(7, true, true, true, false))
        assertEquals(0L, PartidaPlayer.redeLivre(0, true, true, true, false))
        assertEquals(0L, PartidaPlayer.redeLivre(7, false, true, true, false))
        assertEquals(0L, PartidaPlayer.redeLivre(7, true, false, true, false))
        assertEquals(0L, PartidaPlayer.redeLivre(7, true, true, false, false))
        assertEquals(0L, PartidaPlayer.redeLivre(7, true, true, true, true))
    }

    @Test fun soVodAutomaticoComMemoriaERedeConhecidas() {
        fun ok(rede: Long = 7, kbps: Int = 10_000, auto: Boolean = true, vod: Boolean = true,
               progressivo: Boolean = true, poucaRam: Boolean = false, limitada: Boolean = false) =
            PartidaPlayer.elegivel(rede, kbps, auto, vod, progressivo, poucaRam, limitada)
        assertTrue(ok())
        assertFalse(ok(rede = 0))
        assertFalse(ok(kbps = 0))
        assertFalse(ok(kbps = Int.MAX_VALUE))
        assertFalse(ok(auto = false))
        assertFalse(ok(vod = false))
        assertFalse(ok(progressivo = false))
        assertFalse(ok(poucaRam = true))
        assertFalse(ok(limitada = true))
    }

    @Test fun exigeFolgaRealHistoricaEAtual() {
        assertFalse(nova(0).pode())
        assertFalse(nova(39_999).pode())
        assertFalse(nova().pode(agora = 2001))
        assertFalse(nova().pode(agora = 999))
        val p = nova()
        assertFalse(p.pode(buffer = 1_499_999))
        assertTrue(p.pode())
        assertFalse(p.pode())
    }

    @Test fun rangesNaoRenovamTempoNemConsultamDuasVezes() {
        var consultas = 0
        val p = PartidaPlayer(7, 10_000) { _, _ -> consultas++; 40_000 }
        assertFalse(p.pode(buffer = 0))
        p.resposta(origem, 1000)
        p.resposta(origem, 1700)
        assertFalse(p.pode(agora = 2001))
        assertEquals(1, consultas)
    }

    @Test fun trocaDeRedeOuServidorInvalida() {
        val p = nova()
        assertFalse(p.pode(rede = 8))
        assertFalse(p.pode(rede = 7))
        assertFalse(nova().pode(rede = 0))
        assertFalse(nova().also { it.resposta(null, 1100) }.pode())
        assertFalse(nova().also { it.resposta("https://outro.example", 1100) }.pode())
    }

    @Test fun seekPausaERecuperacaoConservamBufferPadrao() {
        assertFalse(nova().also { it.encerrar() }.pode())
        assertFalse(nova().pode(tocando = false))
        assertFalse(nova().pode(velocidade = 1.25f))
        assertFalse(nova().pode(aoVivo = true))
        assertFalse(nova().pode(incidente = 500))
        val p = nova()
        assertFalse(p.pode(recuperando = true))
        assertFalse(p.pode())
    }

    @Test fun resguardoPorDoisMinutosAposIncidente() {
        fun recente(tempo: Long) = PartidaPlayer(7, 10_000) { _, _ -> 40_000 }
            .also { it.resposta(origem, tempo - 500) }.pode(agora = tempo, incidente = 1000)
        assertFalse(recente(120_999))
        assertTrue(recente(121_000))
    }

    @Test fun consultaGeracaoUmaVezAoAtingirOPiso() {
        var consultas = 0
        val p = PartidaPlayer(7, 10_000, autorizar = { consultas++; false }) { _, _ -> 40_000 }
        p.resposta(origem, 1000)
        repeat(10) { assertFalse(p.pode(buffer = 100_000)) }
        assertEquals(0, consultas)
        assertFalse(p.pode())
        assertFalse(p.pode())
        assertEquals(1, consultas)
    }

    @Test fun cacheParcialELacunaLentaNaoProvamVazao() {
        val p = PartidaPlayer(7, 10_000) { _, _ -> error("consultou rede sobre cache") }
        assertFalse(p.pode(agora = 1000, buffer = 1_800_000))
        p.resposta(origem, 15_000)
        assertFalse(p.pode(agora = 15_001, buffer = 1_800_000))
    }

    @Test fun mesmoTituloEUrlExigemOsMesmosCabecalhos() {
        val descartados = mutableListOf<Int>()
        val vaga = CacheSessao.Vaga<Int> { descartados.add(it) }
        fun guardar(id: Int, cab: String) = vaga.guardar(id, "filme", origem, 256, 100, 1L shl 30, cab)
        fun pegar(cab: String) = vaga.pegar("filme", origem, 256, 101, cab)
        val a = "X-Variant: A"
        val b = "X-Variant: B"
        assertTrue(guardar(1, a))
        assertEquals(1, pegar(a))
        assertTrue(guardar(2, a))
        assertEquals(null, pegar(b))
        assertEquals(null, pegar(a))
        assertTrue(guardar(3, b))
        assertEquals(null, pegar(""))
        assertTrue(guardar(4, ""))
        assertEquals(null, pegar(a))
        assertEquals(listOf(2, 3, 4), descartados)
    }
}
