package space.nuvio.nativelegacy

import android.Manifest
import android.app.Activity
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.pm.PackageManager
import android.os.Build
import android.os.Environment
import android.os.storage.StorageManager
import android.os.storage.StorageVolume

// VIDEOS DO PENDRIVE (src/usbvideos.h): o volume removivel, a permissao de SO LEITURA
// de video e o aviso de retirada. Nome de arquivo e caminho nao vao para o log.
internal object PendriveUsb {
    private fun montado(estado: String) =
        estado == Environment.MEDIA_MOUNTED || estado == Environment.MEDIA_MOUNTED_READ_ONLY

    // getDirectory() e da API 30; antes o volume mora em /storage/<uuid>.
    private fun pasta(v: StorageVolume): String? =
        (if (Build.VERSION.SDK_INT >= 30) v.directory?.absolutePath else null)
            ?: v.uuid?.let { "/storage/$it" }

    private fun externo(v: StorageVolume) = v.isRemovable && !v.isPrimary

    // getExternalFilesDirs ficaria mais curto, mas cria pasta no pendrive.
    fun raiz(ctx: Context): String = try {
        ctx.getSystemService(StorageManager::class.java).storageVolumes
            .firstOrNull { externo(it) && montado(it.state) }?.let { pasta(it) } ?: ""
    } catch (_: Exception) { "" }

    // O que se pede. Android 14 deixa a pessoa liberar so parte dos videos.
    fun permissoes(): Array<String> = when {
        Build.VERSION.SDK_INT >= 34 -> arrayOf(Manifest.permission.READ_MEDIA_VIDEO,
            Manifest.permission.READ_MEDIA_VISUAL_USER_SELECTED)
        Build.VERSION.SDK_INT == 33 -> arrayOf(Manifest.permission.READ_MEDIA_VIDEO)
        else -> arrayOf(Manifest.permission.READ_EXTERNAL_STORAGE)
    }

    private fun tem(ctx: Context, p: String) =
        ctx.checkSelfPermission(p) == PackageManager.PERMISSION_GRANTED

    // 0 nenhuma, 1 todos os videos, 2 parte deles.
    fun permissao(ctx: Context): Int = when {
        Build.VERSION.SDK_INT < 33 -> if (tem(ctx, Manifest.permission.READ_EXTERNAL_STORAGE)) 1 else 0
        tem(ctx, Manifest.permission.READ_MEDIA_VIDEO) -> 1
        Build.VERSION.SDK_INT >= 34 &&
            tem(ctx, Manifest.permission.READ_MEDIA_VISUAL_USER_SELECTED) -> 2
        else -> 0
    }

    // RETIRADA. O sistema encerra o processo que segura arquivo aberto no volume:
    // solta na hora, no fio da interface. Os broadcasts vem antes da desmontagem;
    // o StorageVolumeCallback (API 30) repete o aviso.
    private var receptor: BroadcastReceiver? = null
    private var callback: Any? = null

    fun vigiar(act: Activity, saiu: (String) -> Unit) {
        parar(act)
        val r = object : BroadcastReceiver() {
            override fun onReceive(c: Context?, i: Intent?) { i?.data?.path?.let(saiu) }
        }
        val filtro = IntentFilter().apply {
            addAction(Intent.ACTION_MEDIA_EJECT)
            addAction(Intent.ACTION_MEDIA_UNMOUNTED)
            addAction(Intent.ACTION_MEDIA_REMOVED)
            addAction(Intent.ACTION_MEDIA_BAD_REMOVAL)
            addDataScheme("file")
        }
        try {
            // So o sistema envia estas acoes; EXPORTED nao abre nada a outro app.
            if (Build.VERSION.SDK_INT >= 33) act.registerReceiver(r, filtro, Context.RECEIVER_EXPORTED)
            else act.registerReceiver(r, filtro)
            receptor = r
        } catch (_: Exception) {}
        if (Build.VERSION.SDK_INT >= 30) try {
            val cb = object : StorageManager.StorageVolumeCallback() {
                override fun onStateChanged(v: StorageVolume) {
                    if (externo(v) && !montado(v.state)) pasta(v)?.let(saiu)
                }
            }
            act.getSystemService(StorageManager::class.java)
                .registerStorageVolumeCallback(act.mainExecutor, cb)
            callback = cb
        } catch (_: Exception) {}
    }

    fun parar(act: Activity) {
        receptor?.let { try { act.unregisterReceiver(it) } catch (_: Exception) {} }
        receptor = null
        if (Build.VERSION.SDK_INT >= 30) (callback as? StorageManager.StorageVolumeCallback)?.let {
            try { act.getSystemService(StorageManager::class.java).unregisterStorageVolumeCallback(it) }
            catch (_: Exception) {}
        }
        callback = null
    }
}
