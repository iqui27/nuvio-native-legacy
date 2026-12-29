package space.nuvio.nativelegacy

/** Só a primeira partida de VOD progressivo. A recuperação e os limites de
 * memória ficam a cargo do LoadControl normal. Uma instância por abertura. */
internal class PartidaPlayer(
    private val rede: Long,
    private val kbps: Int,
    private val autorizar: () -> Boolean = { true },
    private val medir: (Long, String) -> Int,
) {
    companion object {
        const val MIN_US = 1_500_000L
        private const val MAX_CARGA_MS = 1_000L
        private const val RESGUARDO_MS = 120_000L

        // Aceitar só uma rota validada, sem franquia e de transporte conhecido.
        // Uma rede celular pode anunciar NOT_METERED por tempo limitado.
        fun redeLivre(epoca: Long, semFranquia: Boolean, semVpn: Boolean,
                      wifiOuCabo: Boolean, celular: Boolean): Long =
            if (epoca > 0 && semFranquia && semVpn && wifiOuCabo && !celular) epoca else 0L

        fun elegivel(rede: Long, kbps: Int, auto: Boolean, vod: Boolean,
                     progressivo: Boolean, poucaRam: Boolean, limitada: Boolean): Boolean =
            rede > 0 && kbps in 1..400_000 && auto && vod && progressivo && !poucaRam && !limitada
    }

    @Volatile private var encerrada = false
    @Volatile private var respostaMs = -1L
    private var origem: String? = null

    // Callback do leitor HTTP, antes de entregar bytes ao extrator. Nunca
    // reiniciar o relógio em um segundo Range ou usar a medição de outro host.
    @Synchronized fun resposta(origemFinal: String?, agoraMs: Long) {
        if (encerrada) return
        if (origemFinal.isNullOrBlank() || (origem != null && origem != origemFinal)) {
            encerrada = true
            return
        }
        if (origem != null) return
        origem = origemFinal
        if (rede > 0 && kbps in 1..400_000 && medir(rede, origemFinal) >= kbps * 4)
            respostaMs = agoraMs
        else encerrada = true
    }

    fun encerrar() { encerrada = true }

    // A evidência passada sozinha não basta. A abertura atual precisa ter
    // enchido 1,5 s de mídia em até 1 s, sem incidentes nos últimos dois minutos.
    fun antecipar(redeAtual: Long, agoraMs: Long, incidenteMs: Long, bufferUs: Long,
                  tocando: Boolean, recuperando: Boolean, aoVivo: Boolean, velocidade: Float): Boolean {
        if (encerrada) return false
        if (rede != redeAtual || !tocando || recuperando || aoVivo || velocidade != 1f ||
            (incidenteMs >= 0 && agoraMs - incidenteMs < RESGUARDO_MS)) {
            encerrada = true
            return false
        }
        val inicio = respostaMs
        if (inicio < 0) {
            // Mídia já disponível antes da resposta não comprova vazão.
            if (bufferUs > 0) encerrada = true
            return false
        }
        if (agoraMs - inicio !in 0..MAX_CARGA_MS) {
            encerrada = true
            return false
        }
        if (bufferUs < MIN_US || encerrada) return false
        encerrada = true
        return autorizar()
    }
}
