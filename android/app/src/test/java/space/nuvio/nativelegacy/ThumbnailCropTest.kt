package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

// Black bars in the Kotlin thumbnail paths (ThumbnailCrop): the same cases as tests/miniatura_corte.c for the C engine.
class ThumbnailCropTest {
    // A 480x270 read-back-like picture (RGB luma, black 0) or a 1920x1080 decoded one (black 16): bars at `preto`
    // with +-2 noise, picture at base + (x*7 + y*3) % amp.
    private fun quadro(w: Int, h: Int, preto: Int, t: Int, b: Int, l: Int, r: Int, base: Int, amp: Int,
                       subT: Int = 0, subB: Int = 0): (Int, Int) -> Int = { x, y ->
        val barra = y < t || y >= h - b || x < l || x >= w - r
        if (subT > 0 && y >= h - subB && y < h - subT && x > w / 3 && x < w * 2 / 3 && (x / 6) % 2 == 1) 235
        else if (barra) preto + ((x * 31 + y * 17) % 3) else base + (x * 7 + y * 3) % amp
    }
    private fun perto(v: Int, alvo: Int, tol: Int = 1) = kotlin.math.abs(v - alvo) <= tol

    @Test fun scopePaintedInto1080IsCut() {
        val c = ThumbnailCrop().detectar(1920, 1080, 16, quadro(1920, 1080, 16, 140, 140, 0, 0, 60, 150))
        assertTrue("bars ${c.t}/${c.b}", perto(c.t, 145) && perto(c.b, 145))
        assertEquals(0, c.l); assertEquals(0, c.r); assertEquals(1, c.fonte)
        val p = ThumbnailCrop.preencher(1920, 1080, 16.0 / 9, c, 480, 270)
        // what is left (1920x790) trimmed to 16:9: ~1404 of 1920 wide, centred
        assertTrue("fill ${p.joinToString()}", perto((p[2] * 1920).toInt(), 1404, 4) && perto((p[0] * 1920).toInt(), 258, 3))
    }

    @Test fun fullFrameIsLeftWhole() {
        val c = ThumbnailCrop().detectar(480, 270, 0, quadro(480, 270, 0, 0, 0, 0, 0, 60, 150))
        assertEquals(0, c.t + c.b + c.l + c.r); assertEquals(1, c.fonte)
        val p = ThumbnailCrop.preencher(480, 270, 16.0 / 9, c, 480, 270)
        assertEquals(0.0, p[0], 1e-9); assertEquals(1.0, p[2], 1e-9); assertEquals(1.0, p[3], 1e-9)
    }

    @Test fun pillarboxIsCut() {
        val c = ThumbnailCrop().detectar(1920, 1080, 16, quadro(1920, 1080, 16, 0, 0, 240, 240, 60, 150))
        assertTrue("bars ${c.l}/${c.r}", perto(c.l, 249) && perto(c.r, 249) && c.t == 0)
    }

    @Test fun darkFramesUseTheTitleBarsOnlyWhenTheirOwnRowsAreBlack() {
        val k = ThumbnailCrop()
        val escuro = quadro(1920, 1080, 16, 140, 140, 0, 0, 18, 4)
        assertEquals(4, k.detectar(1920, 1080, 16, escuro).fonte)
        val claro = quadro(1920, 1080, 16, 140, 140, 0, 0, 60, 150)
        k.detectar(1920, 1080, 16, claro); k.detectar(1920, 1080, 16, claro)
        val d = k.detectar(1920, 1080, 16, escuro)
        assertTrue("dark ${d.fonte} ${d.t}", d.fonte == 3 && perto(d.t, 145, 2) && perto(d.b, 145, 2))
        // a mixed-ratio film: a bright full-frame scene and a dim full-frame one are never cut for the 2.39 scenes
        val imax = k.detectar(1920, 1080, 16, quadro(1920, 1080, 16, 0, 0, 0, 0, 60, 150))
        assertEquals(0, imax.t + imax.b)
        val imaxEscuro = k.detectar(1920, 1080, 16, quadro(1920, 1080, 16, 0, 0, 0, 0, 24, 8))
        assertEquals(0, imaxEscuro.t + imaxEscuro.b)
    }

    @Test fun subtitlesInTheBottomBarTakeTheLargerBar() {
        val c = ThumbnailCrop().detectar(1920, 1080, 16, quadro(1920, 1080, 16, 140, 140, 0, 0, 60, 150, 50, 90))
        assertTrue("subtitle ${c.fonte} ${c.t}/${c.b}", c.fonte == 2 && perto(c.t, 145) && perto(c.b, 145))
    }

    @Test fun readBackOfAScopeFilm() {
        // the GPU route: a 2.39 film painted into 16:9, fitted 480x270 read-back (black 0), bars ~35 rows
        val c = ThumbnailCrop().detectar(480, 270, 0, quadro(480, 270, 0, 35, 35, 0, 0, 60, 150))
        assertTrue("read-back bars ${c.t}/${c.b}", perto(c.t, 37) && perto(c.b, 37))
    }
}
