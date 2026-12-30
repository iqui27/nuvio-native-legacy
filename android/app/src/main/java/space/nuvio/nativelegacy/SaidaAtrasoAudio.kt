package space.nuvio.nativelegacy

import android.media.AudioFormat
import androidx.media3.exoplayer.audio.AudioSink.AudioTrackConfig

internal val AudioTrackConfig.pcm: Boolean
    get() = when (encoding) {
        AudioFormat.ENCODING_PCM_8BIT,
        AudioFormat.ENCODING_PCM_16BIT,
        AudioFormat.ENCODING_PCM_FLOAT,
        AudioFormat.ENCODING_PCM_24BIT_PACKED,
        AudioFormat.ENCODING_PCM_32BIT -> true
        else -> false
    }

// Um estado por player, acessado no looper dos callbacks de AnalyticsListener.
// O DefaultAudioSink do Media3 1.8 libera em segundo plano, em fila. O aviso
// pode chegar depois de outro inicio, ate com a mesma configuracao. So o
// ultimo aviso sem inicio pendente invalida a saida mais recente.
internal class SaidaAtrasoAudio {
    private var pendentes = 0
    private var atual: AudioTrackConfig? = null
    private var publicar: ((AudioTrackConfig?) -> Unit)? = null

    fun adotar(ouvinte: (AudioTrackConfig?) -> Unit) {
        publicar = ouvinte
        atual?.let(ouvinte)
    }

    fun iniciar(config: AudioTrackConfig) {
        pendentes++
        atual = config
        publicar?.invoke(config)
    }

    fun liberar() {
        if (pendentes == 0) return
        pendentes--
        if (pendentes == 0) {
            atual = null
            publicar?.invoke(null)
        }
    }
}
