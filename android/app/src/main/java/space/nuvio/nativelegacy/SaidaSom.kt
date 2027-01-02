package space.nuvio.nativelegacy

import android.content.Context
import android.media.AudioAttributes
import android.media.AudioDeviceInfo
import android.media.AudioManager
import android.media.AudioTrack
import android.os.Build
import androidx.media3.exoplayer.audio.AudioSink.AudioTrackConfig
import androidx.media3.exoplayer.audio.DefaultAudioSink.AudioTrackProvider

// Por onde o som sai, para o atraso por saida (src/atrasosaida.c agrupa os
// tipos). Sem permissao nova: nada de nome Bluetooth alem do que o
// AudioDeviceInfo ja entrega.
internal object SaidaSom {
    // Tipos que tocam midia; telefone, earpiece e submix ficam de fora.
    private val TIPOS = setOf(2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 19, 22, 23, 24, 26, 27, 29, 30)

    fun lista(manager: AudioManager): List<Pair<Int, String>> =
        manager.getDevices(AudioManager.GET_DEVICES_OUTPUTS).filter { it.type in TIPOS }.map { d ->
            // Nas saidas do aparelho o nome e o modelo da TV: vai vazio.
            val nome = d.productName?.toString().orEmpty()
            d.type to (if (nome == Build.MODEL) "" else nome)
        }

    // A rota da trilha tocando; sem ela, a que o Android 13 anuncia. 0 = nao sabe.
    fun provavel(manager: AudioManager, trilha: AudioTrack?): Int {
        rota(trilha)?.let { return it }
        if (Build.VERSION.SDK_INT < 33) return 0
        val midia = AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA)
            .setContentType(AudioAttributes.CONTENT_TYPE_MOVIE).build()
        return try { manager.getAudioDevicesForAttributes(midia).firstOrNull()?.type ?: 0 }
        catch (_: Exception) { 0 }
    }

    // routedDevice so responde com a trilha tocando; null = manter o anterior.
    fun rota(trilha: AudioTrack?): Int? {
        val aparelho: AudioDeviceInfo? = try { trilha?.routedDevice } catch (_: Exception) { null }
        return aparelho?.type
    }

    // O provedor de sempre do Media3, so anotando a trilha criada.
    fun provedor(anotar: (AudioTrack) -> Unit): AudioTrackProvider = object : AudioTrackProvider {
        override fun getAudioTrack(config: AudioTrackConfig, attributes: androidx.media3.common.AudioAttributes,
                                   audioSessionId: Int, context: Context?): AudioTrack =
            AudioTrackProvider.DEFAULT.getAudioTrack(config, attributes, audioSessionId, context).also(anotar)

        override fun getAudioTrackChannelConfig(channelCount: Int): Int =
            AudioTrackProvider.DEFAULT.getAudioTrackChannelConfig(channelCount)
    }
}
