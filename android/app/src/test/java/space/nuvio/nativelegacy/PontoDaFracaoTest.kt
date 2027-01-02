package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Test

class PontoDaFracaoTest {
    private val piso = 120_000   // nativeRetomarMinMs(), PLAYER_RETOMAR_MIN_SEG

    @Test fun ateDoisMinutosComecaDoInicio() {
        assertEquals("1% de 6428 s (a TCL, 23/12)", 0L, pontoDaFracao(6_428_448L, 100, piso))
        assertEquals("o proprio piso ainda e o comeco", 0L, pontoDaFracao(6_000_000L, 200, piso))
    }

    @Test fun acimaDoPisoVaiExatamenteAoPonto() {
        assertEquals(257_137L, pontoDaFracao(6_428_448L, 400, piso))
        assertEquals(120_001L, pontoDaFracao(12_000_100L, 100, piso))
    }
}
