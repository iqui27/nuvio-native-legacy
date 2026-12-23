package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Test

class AudioDeOutraFonteTest {
    private fun f(n: Int, idioma: String, codec: String = "eac3", canais: Int = 6, titulo: String = "") =
        FaixaDoador(n, idioma, codec, canais, titulo)

    @Test fun aFaixaEscolhidaNaMaoVenceTudo() {
        val v = listOf(f(0, "en"), f(1, "pt"), f(2, "pt", "ac3"))
        assertEquals(2, escolherFaixaDoador(v, 2, DicaFaixa("pt", "eac3", "", 6), "pt,en"))
        assertEquals("faixa que o arquivo nao tem cai nos idiomas", 1, escolherFaixaDoador(v, 9, null, "pt,en"))
    }

    @Test fun aMemoriaDaSerieEscolheAMaisParecida() {
        val v = listOf(f(0, "pt", "ac3", 2), f(1, "por", "eac3", 6), f(2, "pt", "eac3", 6, "Comentários"))
        assertEquals(1, escolherFaixaDoador(v, -1, DicaFaixa("pt", "eac3", "", 6), "en"))
        assertEquals(2, escolherFaixaDoador(v, -1, DicaFaixa("pt", "eac3", "Comentários", 6), "en"))
    }

    @Test fun semEscolhaValeAOrdemDosIdiomas() {
        val v = listOf(f(0, "eng"), f(1, "pob"), f(2, ""))
        assertEquals("pob e portugues", 1, escolherFaixaDoador(v, -1, null, ",pt,en"))
        assertEquals(0, escolherFaixaDoador(v, -1, null, "fr,en"))
        assertEquals("nenhum idioma: a primeira", 0, escolherFaixaDoador(v, -1, null, "fr"))
        assertEquals(-1, escolherFaixaDoador(emptyList(), -1, null, "pt"))
    }

    @Test fun ondeOOutroArquivoTemSom() {
        assertEquals("tempo igual", 0, cobertura(10_000, 0, 7_200_000, 7_200_000))
        assertEquals("atraso pequeno no comeco nao troca", 0, cobertura(0, 400, 7_200_000, 7_200_000))
        assertEquals("abertura que ele nao tem", -1, cobertura(5_000, 30_000, 7_200_000, 7_230_000))
        assertEquals("depois do fim dele", 1, cobertura(6_900_000, 0, 6_800_000, 7_200_000))
        assertEquals("creditos 4 s mais longos: fica", 0, cobertura(7_199_000, 0, 7_196_000, 7_200_000))
        assertEquals("duracao desconhecida: toca", 0, cobertura(9_000_000, 0, 0, 0))
    }

    @Test fun paraCasarPrefereOIdiomaQueOsDoisTem() {
        val meu = listOf(f(0, "en"), f(1, "es"))
        assertEquals("o do arquivo", 0 to 1, parParaCasar(meu, listOf(f(0, "pt"), f(1, "eng")), 0, 0))
        assertEquals("o do outro", 1 to 0, parParaCasar(meu, listOf(f(0, "es")), 0, 0))
        assertEquals("nenhum em comum: o que toca", 0 to 0, parParaCasar(meu, listOf(f(0, "pt")), 0, 0))
        assertEquals(-1 to -1, parParaCasar(meu, emptyList(), 0, 0))
    }

    @Test fun nomeCurtoDoCodec() {
        assertEquals("eac3", codecCurto("audio/eac3-joc"))
        assertEquals("dts", codecCurto("audio/vnd.dts.hd"))
        assertEquals("truehd", codecCurto("audio/true-hd"))
        assertEquals("aac", codecCurto("aac"))
    }
}
