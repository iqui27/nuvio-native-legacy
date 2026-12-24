package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.common.Format
import androidx.media3.common.MimeTypes
import androidx.media3.extractor.DiscardingTrackOutput
import androidx.media3.extractor.ExtractorOutput
import androidx.media3.extractor.SeekMap
import androidx.media3.extractor.TrackOutput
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
        assertEquals("nenhum dos que tocam, mas ha um em comum", 1 to 2,
            parParaCasar(meu, listOf(f(0, "pt"), f(1, ""), f(2, "spa")), 0, 0))
        assertEquals("nenhum em comum: o que toca", 0 to 0, parParaCasar(meu, listOf(f(0, "pt")), 0, 0))
        assertEquals(-1 to -1, parParaCasar(meu, emptyList(), 0, 0))
    }

    @Test fun aFaixaDepoisDeUmaAtmosEALidaNoExtrator() {
        fun fmt(mime: String) = Format.Builder().setSampleMimeType(mime).build()
        val p = PistasDoExtrator()
        p.chegou(0, fmt(MimeTypes.AUDIO_E_AC3_JOC))   // the extractor lists it twice: Atmos, then plain E-AC-3
        p.chegou(1, fmt(MimeTypes.AUDIO_AC3))
        p.chegou(0, fmt(MimeTypes.AUDIO_E_AC3_JOC))   // a format said again is not a new track
        p.chegou(2, fmt(MimeTypes.AUDIO_AAC))
        assertEquals(listOf(0, 2, 3, -1), listOf(p.lugar(0), p.lugar(1), p.lugar(2), p.lugar(3)))
        val semAtmos = PistasDoExtrator()
        for (i in 0..2) semAtmos.chegou(i, fmt(MimeTypes.AUDIO_E_AC3))
        assertEquals(listOf(0, 1, 2), (0..2).map { semAtmos.lugar(it) })
    }

    // The debrid's placeholder clip is silent: no audio track to ask the length of.
    @Test fun clipeMudoAindaDizQuantoDura() {
        val saida = object : ExtractorOutput {
            override fun track(id: Int, type: Int): TrackOutput = DiscardingTrackOutput()
            override fun endTracks() {}
            override fun seekMap(seekMap: SeekMap) {}
        }
        val vistas = ArrayList<Long>()
        val so = SaidaSoAudio(saida, { vistas.add(it) }, null)
        so.track(0, C.TRACK_TYPE_VIDEO); so.endTracks()
        so.seekMap(SeekMap.Unseekable(C.TIME_UNSET))
        assertEquals("duracao desconhecida nao e duracao", emptyList<Long>(), vistas)
        so.seekMap(SeekMap.Unseekable(15_000_000L))
        assertEquals(listOf(15_000_000L), vistas)
        assertEquals(true, clipeProvisorio(vistas[0] / 1_000_000L, 6_428))
    }

    @Test fun versaoCurtaDeUmVideoCurtoNaoEOAvisoDoServico() {
        assertEquals("episodio de 90 s, versao igual", false, clipeProvisorio(90, 90))
        assertEquals("versao um pouco menor", false, clipeProvisorio(100, 180))
        assertEquals("aviso de 30 s no lugar de um filme", true, clipeProvisorio(30, 7_200))
        assertEquals("no lugar de um episodio de 5 min", true, clipeProvisorio(30, 300))
        assertEquals("quase dois minutos no lugar de um filme", true, clipeProvisorio(119, 7_200))
        assertEquals("nada tocando para comparar", true, clipeProvisorio(90, 0))
        assertEquals("dois minutos ou mais", false, clipeProvisorio(120, 7_200))
        assertEquals("duracao desconhecida", false, clipeProvisorio(0, 7_200))
    }

    @Test fun nomeCurtoDoCodec() {
        assertEquals("eac3", codecCurto("audio/eac3-joc"))
        assertEquals("dts", codecCurto("audio/vnd.dts.hd"))
        assertEquals("truehd", codecCurto("audio/true-hd"))
        assertEquals("aac", codecCurto("aac"))
    }
}
