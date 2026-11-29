package space.nuvio.nativelegacy

// BLACK BARS IN THE SEEK THUMBNAILS (owner 27/11, every title): the same rule as the C engine
// (src/miniatura_motor.c barEixo), for the Kotlin paths (GpuMiniatura.capturar on its read-back, MiniaturaMotor.montar
// on the decoded picture). Each frame finds the bars painted into it, they are cut and the rest fills the 16:9 tile.
// A frame that fills the picture is never cut for the bars other scenes had (films that widen for a few scenes).
//
// A line is bar when it is near black on average and nowhere bright (8-bit scale: mean <= black + 6, every sample
// <= black + 24), ~64 samples per line, read from each edge inwards up to 35 % of the picture. A run that ends on a
// clearly lit line (average >= black + 16 within 3 lines) is firm. Per axis: picture right at one edge -> no bars;
// both firm -> each its own (uneven: subtitles in one bar, the larger on both sides); one firm and the other fading
// into dim picture at least as far -> mirrored; else (a dark frame) the title's usual bars, only where this frame's
// own lines are black that far in too. One instance per title: it remembers the bars clear frames agreed on.
class ThumbnailCrop {
    // Bars to cut in the picture's pixels (margin included). fonte: 1 seen in this frame, 2 uneven, 3 a dark frame
    // that took the title's usual bars, 4 a dark frame that could not tell (nothing cut).
    class Barras(val t: Int, val b: Int, val l: Int, val r: Int, val fonte: Int)

    private val votos = Array(2) { ArrayList<IntArray>() }   // per axis: [a, b, n], thousandths of the picture

    fun detectar(w: Int, h: Int, preto: Int, luma: (Int, Int) -> Int): Barras {
        val v = eixo(0, h, w, preto) { i, k -> luma(k, i) }       // rows: line i, sample k
        val c = eixo(1, w, h, preto) { i, k -> luma(i, k) }       // columns
        return Barras(v[0], v[1], c[0], c[1], maxOf(v[2], c[2]))
    }

    private fun linha(n: Int, preto: Int, amostra: (Int) -> Int, media: IntArray?): Boolean {
        val st = maxOf(1, n / AMOSTRAS)
        var acc = 0L; var mx = 0; var c = 0
        var i = 0
        while (i < n) { val x = amostra(i); acc += x; if (x > mx) mx = x; c++; i += st }
        if (media != null) media[0] = if (c > 0) (acc / c).toInt() else 0
        return c > 0 && acc <= (preto + 6).toLong() * c && mx <= preto + 24
    }

    // Run from one edge (fim = false: line 0 upwards; true: from the last line down). Returns [run, firm].
    private fun lado(ext: Int, n: Int, preto: Int, fim: Boolean, px: (Int, Int) -> Int): IntArray {
        val lim = ext * LIMITE / 100
        fun li(i: Int) = if (fim) ext - 1 - i else i
        var k = 0
        while (k < lim && linha(n, preto, { s -> px(li(k), s) }, null)) k++
        if (k == 0) return intArrayOf(0, 1)
        if (k >= lim) return intArrayOf(k, 0)
        val med = IntArray(1)
        for (d in 0 until 3) {
            if (k + d >= ext) break
            linha(n, preto, { s -> px(li(k + d), s) }, med)
            if (med[0] >= preto + 16) return intArrayOf(k, 1)
        }
        return intArrayOf(k, 0)
    }

    // [A, B, fonte] for one axis; ext = lines across it, n = samples per line.
    private fun eixo(e: Int, ext: Int, n: Int, preto: Int, px: (Int, Int) -> Int): IntArray {
        if (ext < 8 || n < 8) return intArrayOf(0, 0, 1)
        val sa = lado(ext, n, preto, false, px); val sb = lado(ext, n, preto, true, px)
        val a = sa[0]; val fa = sa[1] == 1; val b = sb[0]; val fb = sb[1] == 1
        val tol = maxOf(4, ext / 50)
        var A: Int; var B: Int; var fonte: Int
        val par = par(a, fa, b, fb, tol)
        if (par != null) {
            A = par[0]; B = par[1]; fonte = if (par[2] == 1) 2 else 1
            votar(e, A, B, ext)
        } else {
            val m = memoria(e, ext)
            if (m != null && a >= m[0] - tol && b >= m[1] - tol) { A = m[0]; B = m[1]; fonte = 3 } else { A = 0; B = 0; fonte = 4 }
        }
        val marg = maxOf(2, ext / 200)
        if (A > 0) A += marg
        if (B > 0) B += marg
        if (A + B > ext * 70 / 100) { A = 0; B = 0 }
        return intArrayOf(A, B, fonte)
    }

    private fun par(a: Int, fa: Boolean, b: Int, fb: Boolean, tol: Int): IntArray? {
        if ((fa && a == 0) || (fb && b == 0)) return intArrayOf(0, 0, 0)
        if (fa && fb) return if (kotlin.math.abs(a - b) <= tol) intArrayOf(a, b, 0) else maxOf(a, b).let { intArrayOf(it, it, 1) }
        if (fa && b >= a - tol) return intArrayOf(a, a, 0)
        if (fb && a >= b - tol) return intArrayOf(b, b, 0)
        return null
    }

    private fun votar(e: Int, A: Int, B: Int, ext: Int) {
        val a = A * 1000 / ext; val b = B * 1000 / ext
        val l = votos[e]
        l.firstOrNull { kotlin.math.abs(it[0] - a) <= 10 && kotlin.math.abs(it[1] - b) <= 10 }?.let { it[2]++; return }
        if (l.size >= VOTOS) l.remove(l.minByOrNull { it[2] }!!)
        l.add(intArrayOf(a, b, 1))
    }

    private fun memoria(e: Int, ext: Int): IntArray? {
        val m = votos[e].filter { it[2] >= 2 }.maxByOrNull { it[2] } ?: return null
        return intArrayOf(m[0] * ext / 1000, m[1] * ext / 1000)
    }

    companion object {
        const val AMOSTRAS = 64
        const val LIMITE = 35
        const val VOTOS = 8

        // The part of a picture (w x h, display aspect `aspecto` = width / height as shown) a 16:9 tile shows: the
        // bars cut, then trimmed to 16:9, centred. [x, y, width, height] as fractions of the picture.
        fun preencher(w: Int, h: Int, aspecto: Double, c: Barras, tw: Int, th: Int): DoubleArray {
            var x0 = c.l.toDouble() / w; var x1 = 1.0 - c.r.toDouble() / w
            var y0 = c.t.toDouble() / h; var y1 = 1.0 - c.b.toDouble() / h
            val cw = (x1 - x0) * aspecto; val ch = (y1 - y0)
            if (cw * th > ch * tw) { val nw = ch * tw / th / aspecto; val m = ((x1 - x0) - nw) / 2; x0 += m; x1 -= m }
            else { val nh = cw * th / tw; val m = ((y1 - y0) - nh) / 2; y0 += m; y1 -= m }
            return doubleArrayOf(x0, y0, x1 - x0, y1 - y0)
        }
    }
}
