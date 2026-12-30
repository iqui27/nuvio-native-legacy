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
import androidx.media3.datasource.DataSource
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.exoplayer.source.ProgressiveMediaSource
import space.nuvio.nativelegacy.*
import java.io.IOException
import java.net.HttpURLConnection
import java.net.Proxy
import java.net.URL

private data class Trial(
    val candidate: Boolean, val mode: String, val route: String, val durationMs: Long = 4600
) {
    val reader = if (candidate) "fixed" else "before"
    val source = "http://127.0.0.1:48572/" + mode + "/" + route + ".mkv"
    val label = reader + "_" + mode + "_" + route

    // O redirecionamento permitido é interno ao laboratório. O aplicativo
    // não recebe endereços do Intent e não usa proxy do sistema.
    fun connect(url: URL): HttpURLConnection {
        val expected = "/" + mode + "/"
        if (url.protocol != "http" || url.port != 48572 || url.userInfo != null ||
            url.query != null || url.ref != null ||
            !((url.host == "127.0.0.1" && url.path == expected + route + ".mkv") ||
              (url.host == "localhost" && url.path == expected + "media.mkv")))
            throw IOException("destino fora do laboratório")
        return url.openConnection(Proxy.NO_PROXY) as HttpURLConnection
    }
    fun media(): ProgressiveMediaSource {
        val item=MediaItem.fromUri(source)
        return if (candidate) {
            val targets=DestinosAddon()
            val noRange=SessaoSemRange()
            val factory=DataSource.Factory {
                ParaleloDataSource(null,emptyMap(),destinos=targets,semRange=noRange,novaConexao=::connect)
            }
            ProgressiveMediaSource.Factory(factory,ExtratoresSemRange(noRange))
                .setLoadErrorHandlingPolicy(PoliticaErroParalelo())
                .createMediaSource(item)
        } else {
            val targets=space.nuvio.playlab.control.DestinosAddon()
            val noRange=space.nuvio.playlab.control.SessaoSemRange()
            val factory=DataSource.Factory {
                space.nuvio.playlab.control.ParaleloDataSource(null,emptyMap(),destinos=targets,semRange=noRange,novaConexao=::connect)
            }
            ProgressiveMediaSource.Factory(factory,space.nuvio.playlab.control.ExtratoresSemRange(noRange))
                .setLoadErrorHandlingPolicy(space.nuvio.playlab.control.PoliticaErroParalelo())
                .createMediaSource(item)
        }
    }
}
class LabActivity: Activity() {
    private val main=Handler(Looper.getMainLooper())
    private val schedule=listOf(
        Trial(false,"clip","start"),Trial(true,"clip","start"),
        Trial(false,"echo","start"),Trial(true,"echo","start"),
        Trial(true,"echo","direct"),Trial(false,"echo","direct"),
        Trial(true,"clip","start"),Trial(false,"clip","start"),
        Trial(true,"echo","start"),Trial(false,"echo","start"),
        Trial(false,"echo","direct"),Trial(true,"echo","direct",33000)
    )
    private var number=0
    private var begin=0L
    private var first=-1L
    private var buffering=-1L
    private var count=0
    private var stalled=0L
    private var focused=false
    private var player:ExoPlayer?=null
    private lateinit var root:FrameLayout
    private val trial get()=schedule[number%schedule.size]
    private fun elapsed()=SystemClock.uptimeMillis()-begin
    private fun log(event:String)=Log.i("PlayLab4K","n=" + (number+1) + " case=" + trial.label + " ms=" + elapsed() + " " + event)
    private fun idle() {
        root.removeAllViews()
        root.addView(TextView(this).apply {
            setTextColor(Color.WHITE)
            textSize=28f
            gravity=Gravity.CENTER
            text="Laboratório 4K   •   " + (number+1) + "\n" + trial.label + "\nOK para medir"
        })
        Log.i("PlayLab4K","n="+(number+1)+" case="+trial.label+" event=idle")
    }
    override fun onCreate(state:Bundle?) {
        super.onCreate(state)
        root=FrameLayout(this)
        root.setBackgroundColor(Color.BLACK)
        setContentView(root)
        idle()
    }
    override fun onWindowFocusChanged(hasFocus:Boolean) {
        super.onWindowFocusChanged(hasFocus)
        focused=hasFocus
    }
    override fun onPause() {
        finishTrial("background")
        super.onPause()
    }
    override fun onKeyDown(keyCode:Int,e:KeyEvent):Boolean {
        if(keyCode!=KeyEvent.KEYCODE_DPAD_CENTER && keyCode!=KeyEvent.KEYCODE_ENTER)
            return super.onKeyDown(keyCode,e)
        if(focused && e.repeatCount==0 && player==null) startTrial(e.eventTime)
        return true
    }
    private fun startTrial(eventTime:Long) {
        begin=eventTime
        first=-1L; buffering=-1L; count=0; stalled=0L
        log("event=ok event_uptime="+begin)
        val surface=SurfaceView(this)
        root.removeAllViews()
        root.addView(surface)
        val current=ExoPlayer.Builder(this).build()
        player=current
        current.volume=0f
        current.addListener(object : Player.Listener {
            override fun onPlayerError(error:PlaybackException) {
                if(current!==player)return
                val range=generateSequence<Throwable>(error){it.cause}.take(12)
                    .any{it.message.orEmpty().contains("Content-Range invalido para 5490452775-5491501350")}
                log("event=error code="+error.errorCode+" range="+range)
                main.post { if(current===player)finishTrial(if(range)"range" else "error") }
            }
            override fun onPlaybackStateChanged(state:Int) {
                if(current!==player)return
                if(first>=0 && state==Player.STATE_BUFFERING && buffering<0) {
                    count++
                    buffering=elapsed()
                }
                if(state==Player.STATE_READY && buffering>=0) {
                    stalled+=elapsed()-buffering
                    buffering=-1L
                }
                log("event=state value="+state)
            }
            override fun onVideoSizeChanged(s:VideoSize) {
                if(current===player)log("event=size width="+s.width+" height="+s.height)
            }
            override fun onRenderedFirstFrame() {
                if(current!==player || first>=0)return
                first=elapsed()
                val v=current.videoFormat
                val a=current.audioFormat
                log("event=frame width="+v?.width+" height="+v?.height+" video="+v?.sampleMimeType+
                    " fps="+v?.frameRate+" audio="+a?.sampleMimeType+" channels="+a?.channelCount+" hz="+a?.sampleRate)
                main.postDelayed({if(current===player)finishTrial("sample")},trial.durationMs)
            }
        })
        current.setVideoSurfaceView(surface)
        current.setMediaSource(trial.media())
        current.prepare()
        current.play()
        main.postDelayed({if(current===player && first<0)finishTrial("timeout")},20000)
    }
    private fun finishTrial(why:String) {
        val current=player ?: return
        player=null
        main.removeCallbacksAndMessages(null)
        current.videoDecoderCounters?.ensureUpdated()
        val v=current.videoDecoderCounters
        if(buffering>=0)stalled+=elapsed()-buffering
        log("event=finish why="+why+" first_ms="+first+" media_ms="+current.currentPosition+
            " rendered="+v?.renderedOutputBufferCount+" dropped="+v?.droppedBufferCount+
            " stalls="+count+" stalled_ms="+stalled)
        current.release()
        number++
        idle()
    }
}
