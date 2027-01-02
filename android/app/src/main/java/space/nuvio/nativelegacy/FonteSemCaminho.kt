package space.nuvio.nativelegacy

import android.net.Uri
import androidx.media3.common.PlaybackException
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSourceException
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.TransferListener
import java.io.IOException

// ARQUIVO DA PESSOA (file://, videos do pendrive). A excecao de arquivo do sistema
// traz o caminho inteiro na mensagem e o Media3 a escreve no logcat: so o codigo passa.
internal class FonteSemCaminho(private val base: DataSource.Factory) : DataSource.Factory {
    override fun createDataSource(): DataSource {
        val d = base.createDataSource()
        return object : DataSource {
            private fun <T> calar(corpo: () -> T): T = try { corpo() } catch (e: IOException) {
                throw DataSourceException((e as? DataSourceException)?.reason
                    ?: PlaybackException.ERROR_CODE_IO_UNSPECIFIED)
            }
            override fun addTransferListener(transferListener: TransferListener) =
                d.addTransferListener(transferListener)
            override fun open(dataSpec: DataSpec): Long = calar { d.open(dataSpec) }
            override fun read(buffer: ByteArray, offset: Int, length: Int): Int =
                calar { d.read(buffer, offset, length) }
            override fun getUri(): Uri? = d.uri
            override fun close() = calar { d.close() }
        }
    }
}
