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
import androidx.media3.datasource.AssetDataSource
import androidx.media3.datasource.DataSource
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.exoplayer.analytics.AnalyticsListener
import androidx.media3.exoplayer.source.ProgressiveMediaSource

/** O ensaio usa somente os quatro assets do APK. Nenhum dado vem do Intent. */
class LabActivity : Activity() {
    private data class Case(val label: String, val file: String)

    private val choices = listOf(
        Case("avc_mkv", "avc.mkv"),
        Case("hevc_mkv", "hevc.mkv"),
        Case("avc_mp4", "avc.mp4"),
        Case("avc_nob_mkv", "avc_nob.mkv")
    )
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
            text = "Laboratório local 4K • ${number + 1}\n${trial.label}\nOK para medir"
        })
        Log.i("PlayLab4K", "n=${number + 1} case=${trial.label} event=idle")
    }

    override fun onCreate(state: Bundle?) {
        super.onCreate(state)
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
        // Leitor único para MKV e MP4. Não há DefaultDataSource, cache ou cliente HTTP.
        val data = DataSource.Factory { AssetDataSource(applicationContext) }
        val item = MediaItem.fromUri("asset:///${trial.file}")
        current.setMediaSource(ProgressiveMediaSource.Factory(data).createMediaSource(item))
        current.setVideoSurfaceView(surface)
        current.prepare()
        current.play()
        main.postAtTime({
            if (current === player && first < 0) finishTrial("timeout")
        }, begin + 20_000L)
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
            " width=${video?.width ?: -1} height=${video?.height ?: -1} decoder=$decoder")
    }

    private fun finishTrial(why: String) {
        val current = player ?: return
        player = null
        main.removeCallbacksAndMessages(null)
        snapshot(current, "event=finish why=$why")
        current.release()
        number++
        idle()
    }
}
