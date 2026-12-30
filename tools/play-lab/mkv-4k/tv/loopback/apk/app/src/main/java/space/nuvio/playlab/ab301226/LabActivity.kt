package space.nuvio.playlab.ab301226

import android.app.Activity
import android.graphics.Color
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import android.util.Log
import android.view.Gravity
import android.view.KeyEvent
import android.view.SurfaceView
import android.widget.FrameLayout
import android.widget.TextView
import androidx.media3.common.MediaItem
import androidx.media3.common.PlaybackException
import androidx.media3.common.Player
import androidx.media3.common.VideoSize
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultHttpDataSource
import java.io.IOException
import java.net.ProxySelector
import space.nuvio.nativelegacy.*
import androidx.media3.datasource.DataSource
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.exoplayer.analytics.AnalyticsListener
import androidx.media3.exoplayer.source.ProgressiveMediaSource

/** One active trial, one closed-over origin. No Intent data or external source. */
class LabActivity : Activity() {
    private enum class Case(val label: String) {
        DEFAULT("default_loop"), BEFORE("before_loop"), FIXED("fixed_loop")
    }

    private var server: LoopServer? = null
    private val setup = Handler(Looper.getMainLooper())
    private val choices = listOf(Case.DEFAULT, Case.BEFORE, Case.FIXED)
    private val schedule = choices + choices.asReversed()
    private val main = Handler(Looper.getMainLooper())
    private lateinit var root: FrameLayout
    private var number = 0
    private val trial get() = schedule[number % schedule.size]
    private var focused = false
    private var player: ExoPlayer? = null
    private var begin = 0L
    private var first = -1L
    private var ready = -1L
    private var buffering = -1L
    private var stalled = 0L
    private var count = 0
    private var playingSeen = false
    private var paused = -1L
    private var pauseCount = 0
    private var pausedMs = 0L
    private var decoder = "unknown"

    private fun elapsed() = SystemClock.uptimeMillis() - begin

    private fun log(data: String) = Log.i(
        "PlayLab4K", "n=${number + 1} case=${trial.label} ms=${elapsed()} $data"
    )

    private fun idle() {
        root.removeAllViews()
        root.addView(TextView(this).apply {
            setTextColor(Color.WHITE)
            textSize = 28f
            gravity = Gravity.CENTER
            text = "Laboratório HTTP local 4K • ${number + 1}\n${trial.label}\nOK para medir"
        })
        Log.i("PlayLab4K", "n=${number + 1} case=${trial.label} event=idle")
    }

    override fun onCreate(state: Bundle?) {
        super.onCreate(state)
        ProxySelector.setDefault(LocalOnly)
        root = FrameLayout(this)
        root.setBackgroundColor(Color.BLACK)
        setContentView(root)
        idle()
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        focused = hasFocus
    }

    override fun onPause() {
        finishTrial("background")
        super.onPause()
    }

    override fun onKeyDown(keyCode: Int, event: KeyEvent): Boolean {
        if (keyCode != KeyEvent.KEYCODE_DPAD_CENTER && keyCode != KeyEvent.KEYCODE_ENTER) {
            return super.onKeyDown(keyCode, event)
        }
        if (focused && event.repeatCount == 0 && player == null) startTrial(event.eventTime)
        return true
    }

    private fun startTrial(eventTime: Long) {
        begin = eventTime
        first = -1L
        ready = -1L
        buffering = -1L
        stalled = 0
        count = 0
        playingSeen = false
        paused = -1L
        pauseCount = 0
        pausedMs = 0L
        decoder = "unknown"
        log("event=ok event_uptime=$begin")
        val surface = SurfaceView(this)
        root.removeAllViews()
        root.addView(surface)
        val current = ExoPlayer.Builder(this).build()
        player = current
        current.volume = 0f
        current.addAnalyticsListener(object : AnalyticsListener {
            override fun onVideoDecoderInitialized(
                eventTime: AnalyticsListener.EventTime,
                decoderName: String,
                initializedTimestampMs: Long,
                initializationDurationMs: Long
            ) {
                if (current !== player) return
                val id = decoderName.lowercase()
                decoder = when {
                    id.startsWith("c2.android.") || id.startsWith("omx.google.") -> "software"
                    id.contains(".mtk.") || id.contains(".mediatek.") -> "mtk"
                    else -> "vendor"
                }
            }
        })
        current.addListener(object : Player.Listener {
            override fun onPlayerError(error: PlaybackException) {
                if (current !== player) return
                log("event=error code=${error.errorCode}")
                main.post { if (current === player) finishTrial("error") }
            }

            override fun onPlaybackStateChanged(playbackState: Int) {
                if (current !== player) return
                val now = elapsed()
                if (playbackState == Player.STATE_READY) {
                    if (ready < 0) ready = now
                    if (buffering >= 0) {
                        stalled += now - buffering
                        buffering = -1L
                    }
                } else if (ready >= 0 && playbackState == Player.STATE_BUFFERING && buffering < 0) {
                    count++
                    buffering = now
                }
                log("event=state value=$playbackState")
            }

            override fun onIsPlayingChanged(isPlaying: Boolean) {
                if (current !== player) return
                if (isPlaying) {
                    playingSeen = true
                    if (paused >= 0) {
                        pausedMs += elapsed() - paused
                        paused = -1L
                    }
                } else if (playingSeen && paused < 0) {
                    pauseCount++
                    paused = elapsed()
                }
            }

            override fun onVideoSizeChanged(videoSize: VideoSize) {
                if (current === player) {
                    log("event=size width=${videoSize.width} height=${videoSize.height}")
                }
            }

            override fun onRenderedFirstFrame() {
                if (current !== player || first >= 0) return
                first = elapsed()
                val v = current.videoFormat
                val a = current.audioFormat
                log("event=frame width=${v?.width ?: -1} height=${v?.height ?: -1}" +
                    " video=${v?.sampleMimeType ?: "unknown"} fps=${v?.frameRate ?: -1f}" +
                    " audio=${a?.sampleMimeType ?: "unknown"} channels=${a?.channelCount ?: -1}" +
                    " hz=${a?.sampleRate ?: -1} decoder=$decoder")
                for (sec in 5..30 step 5) {
                    main.postAtTime({
                        if (current === player) snapshot(current, "event=window sec=$sec")
                    }, begin + first + sec * 1000L)
                }
                main.postAtTime({
                    if (current === player) finishTrial("sample")
                }, begin + first + 33_000L)
            }
        })
        current.setVideoSurfaceView(surface)
        Thread({
            val opened = try {
                val size = assets.openFd("avc.mkv").use { it.length }
                check(size == 68_302_716L)
                LoopServer(size) { assets.openFd("avc.mkv").createInputStream() }
            } catch (_: Exception) {
                null
            }
            setup.post {
                if (current !== player) {
                    opened?.close()
                    return@post
                }
                if (opened == null) {
                    log("event=error code=-301")
                    finishTrial("error")
                    return@post
                }
                server = opened
                LocalOnly.allowed = opened.uri
                try {
                    check(ProxySelector.getDefault() === LocalOnly)
                    current.setMediaSource(media(opened))
                    current.prepare()
                    current.play()
                } catch (_: Exception) {
                    log("event=error code=-302")
                    finishTrial("error")
                }
            }
        }, "lab-start").start()
        main.postAtTime({
            if (current === player && first < 0) finishTrial("timeout")
        }, begin + 20_000L)
    }

    private fun media(origin: LoopServer): ProgressiveMediaSource {
        val item = MediaItem.fromUri(origin.uri)
        fun measured(factory: DataSource.Factory) = DataSource.Factory {
            val ds = factory.createDataSource()
            object : DataSource by ds {
                override fun open(dataSpec: DataSpec): Long {
                    if (dataSpec.uri.toString() != origin.uri ||
                        dataSpec.httpMethod != DataSpec.HTTP_METHOD_GET ||
                        ProxySelector.getDefault() !== LocalOnly || LocalOnly.allowed != origin.uri) {
                        throw IOException("Out-of-scope media request")
                    }
                    return ds.open(dataSpec)
                }

                override fun read(buffer: ByteArray, offset: Int, length: Int): Int {
                    val n = ds.read(buffer, offset, length)
                    if (n > 0) origin.read.addAndGet(n.toLong())
                    return n
                }
            }
        }
        val factory = when (trial) {
            Case.DEFAULT -> {
                val http = DefaultHttpDataSource.Factory()
                    .setAllowCrossProtocolRedirects(false)
                    .setDefaultRequestProperties(origin.headers)
                ProgressiveMediaSource.Factory(measured(http))
            }
            Case.BEFORE -> {
                val targets = space.nuvio.playlab.control.DestinosAddon()
                val noRange = space.nuvio.playlab.control.SessaoSemRange()
                val data = measured {
                    space.nuvio.playlab.control.ParaleloDataSource(
                        null, emptyMap(), destinos = targets, semRange = noRange, novaConexao = origin::connect
                    )
                }
                ProgressiveMediaSource.Factory(data, space.nuvio.playlab.control.ExtratoresSemRange(noRange))
                    .setLoadErrorHandlingPolicy(space.nuvio.playlab.control.PoliticaErroParalelo())
            }
            Case.FIXED -> {
                val targets = DestinosAddon()
                val noRange = SessaoSemRange()
                val data = measured {
                    ParaleloDataSource(
                        null, emptyMap(), destinos = targets, semRange = noRange, novaConexao = origin::connect
                    )
                }
                ProgressiveMediaSource.Factory(data, ExtratoresSemRange(noRange))
                    .setLoadErrorHandlingPolicy(PoliticaErroParalelo())
            }
        }
        return factory.createMediaSource(item)
    }

    /** Totais cumulativos. O primeiro buffer e uma parada após READY são eventos distintos. */
    private fun snapshot(current: ExoPlayer, event: String) {
        val counters = current.videoDecoderCounters
        counters?.ensureUpdated()
        val now = elapsed()
        val stallsMs = stalled + if (buffering >= 0) now - buffering else 0L
        val pausesMs = pausedMs + if (paused >= 0) now - paused else 0L
        val video = current.videoFormat
        log("$event first_ms=$first ready_ms=$ready media_ms=${current.currentPosition}" +
            " buffer_ms=${current.totalBufferedDuration} queued=${counters?.queuedInputBufferCount ?: -1}" +
            " drop_input=${counters?.droppedInputBufferCount ?: -1}" +
            " drop_key=${counters?.droppedToKeyframeCount ?: -1}" +
            " dropped=${counters?.droppedBufferCount ?: -1}" +
            " rendered=${counters?.renderedOutputBufferCount ?: -1}" +
            " offset_us=${counters?.totalVideoFrameProcessingOffsetUs ?: -1L}" +
            " offset_n=${counters?.videoFrameProcessingOffsetCount ?: -1}" +
            " stalls=$count stalled_ms=$stallsMs pauses=$pauseCount paused_ms=$pausesMs" +
            " width=${video?.width ?: -1} height=${video?.height ?: -1} decoder=$decoder" +
            (server?.metrics() ?: " bytes=0 read_bytes=0 requests=0 errors=1 rejected=0 aborted=0 range206=0 full200=0"))
    }

    private fun finishTrial(why: String) {
        val current = player ?: return
        player = null
        main.removeCallbacksAndMessages(null)
        snapshot(current, "event=finish why=$why")
        try {
            current.release()
        } finally {
            LocalOnly.allowed = null
            server?.close()
            server = null
        }
        number++
        idle()
    }
}
