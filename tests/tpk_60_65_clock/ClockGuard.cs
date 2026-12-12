// Proves Tizen 6.0/6.5 clock protection vs 7.0+ and NV_TPK40 using real tizen-tpk/Video.cs.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Threading.Tasks;
using NuvioTpk;
using Tizen.Multimedia;

class ClockGuard
{
    static readonly Queue<Action> Queue = new Queue<Action>();
    static Video video;
    static int failures, presos, alvoPreso, lentas, buscou, buscaFalhou;

    static void Check(bool ok, string what)
    {
        Console.WriteLine((ok ? "  ok: " : "  FAIL: ") + what);
        if (!ok) failures++;
    }

    static FieldInfo VideoField(string name) =>
        typeof(Video).GetField(name, BindingFlags.Instance | BindingFlags.NonPublic);

    static MethodInfo VideoMethod(string name) =>
        typeof(Video).GetMethod(name, BindingFlags.Instance | BindingFlags.NonPublic);

    static void Entry(string field, params object[] args) =>
        ((Delegate)VideoField(field).GetValue(video)).DynamicInvoke(args);

    static void Pump()
    {
        for (;;)
        {
            Action a;
            lock (Queue) { if (Queue.Count == 0) return; a = Queue.Dequeue(); }
            a();
        }
    }

    static void Wait(Func<bool> ready, string msg = "host responded")
    {
        var sw = Stopwatch.StartNew();
        while (!ready() && sw.ElapsedMilliseconds < 3000)
        {
            Pump();
            Thread.Sleep(1);
        }
        Check(ready(), msg);
    }

    static void Setup(string tizenVersao)
    {
        lock (Queue) Queue.Clear();
        Player.All.Clear();
        Player.Defer = false;
        presos = 0;
        alvoPreso = -999;
        lentas = 0;
        buscou = 0;
        buscaFalhou = 0;
        video = new Video(() => new Display(), a => { lock (Queue) Queue.Enqueue(a); },
                          Path.GetTempPath(), 1920, 1080, tizenVersao);
        VideoField("PrazoPararMs")?.SetValue(video, 150);
    }

    static void Open()
    {
        var p = Marshal.StringToHGlobalAnsi("https://test/movie");
        try { Entry("fAbrir", p, IntPtr.Zero, (uint)1); }
        finally { Marshal.FreeHGlobal(p); }
    }

    static void CloseSession()
    {
        if (video == null) return;
        Entry("fParar");
        if (Player.All.Count > 0)
            Wait(() => Player.All.TrueForAll(p => p.Disposed), "players disposed");
    }

    static void InvokeLerTique()
    {
        object fio = VideoField("fio").GetValue(video);
        int minha = (int)VideoField("sessao").GetValue(video);
        int ger = (int)VideoField("posGer").GetValue(video);
        VideoMethod("LerTique").Invoke(video, new object[] { fio, minha, ger });
    }

    static void TestVersionParser()
    {
        Console.WriteLine("== Video.RelogioProtegidoTizen parser");
        Check(Video.RelogioProtegidoTizen("6.0"), "6.0 -> true");
        Check(Video.RelogioProtegidoTizen("6.5"), "6.5 -> true");
        Check(Video.RelogioProtegidoTizen("6.0.0"), "6.0.0 -> true");
        Check(Video.RelogioProtegidoTizen("6.5.1"), "6.5.1 -> true");
        Check(Video.RelogioProtegidoTizen("6"), "6 -> true");
        Check(!Video.RelogioProtegidoTizen("7.0"), "7.0 -> false");
        Check(!Video.RelogioProtegidoTizen("7.0.0"), "7.0.0 -> false");
        Check(!Video.RelogioProtegidoTizen("8.0"), "8.0 -> false");
        Check(!Video.RelogioProtegidoTizen("9.0"), "9.0 -> false");
        Check(!Video.RelogioProtegidoTizen("10.0"), "10.0 -> false");
        Check(!Video.RelogioProtegidoTizen("4.0"), "4.0 -> false");
        Check(!Video.RelogioProtegidoTizen("5.0"), "5.0 -> false");
        Check(!Video.RelogioProtegidoTizen("6.1"), "6.1 -> false");
        Check(!Video.RelogioProtegidoTizen("6.6"), "6.6 -> false");
        Check(!Video.RelogioProtegidoTizen(null), "null -> false");
        Check(!Video.RelogioProtegidoTizen(""), "empty -> false");
        Check(!Video.RelogioProtegidoTizen("?"), "? -> false");
        Check(!Video.RelogioProtegidoTizen("-6.0"), "-6.0 -> false");
    }

    static void AssertProtected(string label, string versaoArg)
    {
        Console.WriteLine("== expect PROTECTED clock (" + label + ")");
        Setup(versaoArg);
        Player.Defer = true;
        Open();
        Wait(() => Player.All.Count == 1 && Player.All[0].RawState == PlayerState.Preparing, "preparing started");
        var p = Player.All[0];
        p.ResetCounters();

        int stop = 0;
        video.IniciaRelogio(() => Volatile.Read(ref stop) != 0);
        Thread.Sleep(180);
        Volatile.Write(ref stop, 1);
        Thread.Sleep(60);
        Check(p.StateCalls == 0 && p.PositionCalls == 0, "opening: clock thread skipped polling (StateCalls=0)");

        Player.Defer = false;
        p.Prepared.SetResult(true);
        Wait(() => p.Starts == 1, "playback started");

        // Seeking: clock thread skips polling while SetPlayPositionAsync is pending.
        p.SeekPending = new TaskCompletionSource<bool>();
        Entry("fBuscar", 120000);
        Wait(() => p.SeekCalls == 1, "seek entered");
        p.ResetCounters();

        int stopSeek = 0;
        video.IniciaRelogio(() => Volatile.Read(ref stopSeek) != 0);
        Thread.Sleep(180);
        Volatile.Write(ref stopSeek, 1);
        Thread.Sleep(60);
        Check(p.StateCalls == 0 && p.PositionCalls == 0, "buscando: clock thread skipped polling (StateCalls=0)");

        p.SeekPending.SetResult(true);
        Thread.Sleep(50);
        Pump();

        // Single failure outside open/seek does NOT fire EV_PRESO; clean poll resets counter; two consecutive fire EV_PRESO.
        p.FailPosition = true;
        InvokeLerTique();
        Pump();
        Check(presos == 0, "1st InvalidOperationException outside open/seek does not fire EV_PRESO");

        p.FailPosition = false;
        InvokeLerTique();
        Pump();
        Check(presos == 0 && p.PositionCalls >= 1, "clean poll succeeds and resets failure counter");

        p.FailPosition = true;
        InvokeLerTique();
        Pump();
        Check(presos == 0, "1st failure after reset still does not fire EV_PRESO");

        InvokeLerTique();
        Pump();
        Check(presos == 1 && alvoPreso == -1, "2nd consecutive failure fires EV_PRESO");

        // Clean seek completion also resets pollFailures.
        presos = 0;
        alvoPreso = -999;
        p.FailPosition = false;
        InvokeLerTique();   // ensure clean baseline
        p.FailPosition = true;
        InvokeLerTique();   // pollFailures == 1
        Check(presos == 0, "1st failure before seek does not fire EV_PRESO");
        p.SeekPending = null;
        Entry("fBuscar", 60000);
        Wait(() => p.SeekCalls == 2, "reset seek completed");
        Thread.Sleep(40);
        Pump();
        InvokeLerTique();   // must be 1st failure again after seek reset!
        Pump();
        Check(presos == 0, "seek completion reset pollFailures (next single fail does not fire EV_PRESO)");

        // If SetPlayPositionAsync outlives the timeout but finishes later, the
        // seek window closes and the protected clock polls again (live channels
        // are not reopened by the core, so this must not wait for a replacement).
        VideoField("PrazoBuscarMs")?.SetValue(video, 30);
        presos = 0; buscou = 0; buscaFalhou = 0;
        p.SeekPending = new TaskCompletionSource<bool>();
        Entry("fBuscar", 180000);
        Wait(() => p.SeekCalls == 3, "timed-out seek entered");
        Wait(() => presos == 1, "seek timeout reported EV_PRESO");
        p.SeekPending.SetResult(true);
        Wait(() => !(bool)VideoField("buscando").GetValue(video), "late seek completion closed the seek window");
        Check(buscou == 1 && buscaFalhou == 0, "late successful seek emitted EV_BUSCOU");

        p.ResetCounters();
        int stopLate = 0;
        video.IniciaRelogio(() => Volatile.Read(ref stopLate) != 0);
        Thread.Sleep(180);
        Volatile.Write(ref stopLate, 1);
        Thread.Sleep(60);
        Check(p.PositionCalls >= 1, "after late seek completion: protected clock polls again");

        CloseSession();
    }

    static void AssertUnprotected(string label, string versaoArg)
    {
        Console.WriteLine("== expect UNPROTECTED legacy clock (" + label + ")");
        Setup(versaoArg);
        Player.Defer = true;
        Open();
        Wait(() => Player.All.Count == 1 && Player.All[0].RawState == PlayerState.Preparing, "preparing started");
        var p = Player.All[0];
        p.ResetCounters();

        int stop = 0;
        video.IniciaRelogio(() => Volatile.Read(ref stop) != 0);
        Thread.Sleep(180);
        Volatile.Write(ref stop, 1);
        Thread.Sleep(60);
        Check(p.StateCalls >= 1 && p.PositionCalls == 0, "opening: legacy clock polled player.State");

        Player.Defer = false;
        p.Prepared.SetResult(true);
        Wait(() => p.Starts == 1, "playback started");

        p.SeekPending = new TaskCompletionSource<bool>();
        Entry("fBuscar", 120000);
        Wait(() => p.SeekCalls == 1, "seek entered");
        p.ResetCounters();

        int stopSeek = 0;
        video.IniciaRelogio(() => Volatile.Read(ref stopSeek) != 0);
        Thread.Sleep(180);
        Volatile.Write(ref stopSeek, 1);
        Thread.Sleep(60);
        Check(p.PositionCalls >= 1, "buscando: legacy clock still polled GetPlayPosition");

        p.SeekPending.SetResult(true);
        Thread.Sleep(50);
        Pump();

        p.FailPosition = true;
        InvokeLerTique();
        Pump();
        Check(presos == 1 && alvoPreso == -1, "1st InvalidOperationException immediately fires EV_PRESO");

        CloseSession();
    }

    static int Main()
    {
        NvVid.Registrar = (a, b, c, d, e, f, g) => { };
        NvVid.RegistrarFaixas = a => { };
        NvVid.RegistrarAspecto = a => { };
        NvVid.RegistrarPosLida = _ => { };
        NvVid.RegistrarGeracao = a => { };
        NvVid.RegistrarBuscaGeracao = a => { };
        NvVid.ErroGeracao = (g, c, p) => { };
        NvVid.Evento = (t, a, b) =>
        {
            if (t == 9) { alvoPreso = a; Interlocked.Increment(ref presos); }
            if (t == 10) Interlocked.Increment(ref lentas);
            if (t == 11) Interlocked.Increment(ref buscou);
            if (t == 12) Interlocked.Increment(ref buscaFalhou);
        };
        NvVid.LogNativo = _ => { };
        NvVid.Faixa = (a, b, c) => { };
        NvVid.FaixasFim = (a, b) => { };
        NvVid.Legenda = (t, d) => { };
        NvVid.Posicao = (m, mot, c, n) => { };
        NvVid.Suspenso = _ => { };
        NvVid.Voltou = () => { };

        TestVersionParser();

#if NV_TPK40
        Console.WriteLine("--- Profile: NV_TPK40 (Tizen 4/5 dedicated) ---");
        AssertProtected("NV_TPK40 + null", null);
#elif NV_API8
        Console.WriteLine("--- Profile: NV_API8 (NuvioTpk60) ---");
        AssertProtected("NV_API8 + 6.0", "6.0");
        AssertUnprotected("NV_API8 + 7.0", "7.0");
        AssertUnprotected("NV_API8 + null", null);
#elif NV_API9
        Console.WriteLine("--- Profile: NV_API9 (shared NuvioTpk65 for 6.5 and 7.0) ---");
        AssertProtected("NV_API9 + 6.5", "6.5");
        AssertUnprotected("NV_API9 + 7.0", "7.0");
        AssertUnprotected("NV_API9 + null", null);
        AssertUnprotected("NV_API9 + empty", "");
        AssertUnprotected("NV_API9 + ?", "?");
#elif NV_API11
        Console.WriteLine("--- Profile: NV_API11 (NuvioTpk 8+) ---");
        Check(VideoField("opening") == null, "NV_API11 has no opening field compiled in");
        Check(VideoField("pollFailures") == null, "NV_API11 has no pollFailures field compiled in");
        Check(VideoField("protegeRelogio") == null, "NV_API11 has no protegeRelogio field compiled in");
        AssertUnprotected("NV_API11 + 6.5", "6.5");
#else
#error Define one of NV_TPK40, NV_API8, NV_API9, NV_API11
#endif

        Console.WriteLine("tpk_60_65_clock: " + (failures == 0 ? "PASS" : failures + " FAILURE(S)"));
        return failures == 0 ? 0 : 1;
    }
}

namespace Tizen.Multimedia
{
    public enum PlayerState { Idle, Preparing, Ready, Playing, Paused }
    public enum PlayerDisplayMode { LetterBox, Roi, FullScreen }
    public class Rectangle { public Rectangle(int x, int y, int w, int h) { } }
    public class Display { }
    public class MediaUriSource { public MediaUriSource(string s) { } }
    public class Info { public int Selected { get; set; } public int GetCount() => 1; public string GetLanguageCode(int i) => "eng"; }
    public class Props { public int Channels = 2, SampleRate = 48000, Fps = 24, BitRate = 4200000; public Props Size => this; public int Width = 1920, Height = 1080; }
    public class Stream { public string GetVideoCodec() => "H264"; public string GetAudioCodec() => "AAC"; public int GetDuration() => 60000; public Props GetVideoProperties() => new Props(); public Props GetAudioProperties() => new Props(); }
    public class Settings { public PlayerDisplayMode Mode { get; set; } public void SetRoi(Rectangle r) { } }
    public class Event : EventArgs { public int Error, Percent, Duration; public string Reason, Text; }
    public class Player
    {
        public IntPtr Handle => new IntPtr(1);
        public static List<Player> All = new List<Player>();
        public static bool Defer;
        public TaskCompletionSource<bool> Prepared = new TaskCompletionSource<bool>();
        public Player() { All.Add(this); }
        public bool Disposed, FailPosition;
        public int Starts, SeekCalls;
        int stateCalls, positionCalls;
        public int StateCalls => Volatile.Read(ref stateCalls);
        public int PositionCalls => Volatile.Read(ref positionCalls);
        public void ResetCounters() { Volatile.Write(ref stateCalls, 0); Volatile.Write(ref positionCalls, 0); }
        public TaskCompletionSource<bool> SeekPending;
        PlayerState state;
        public PlayerState RawState => state;
        public PlayerState State
        {
            get { Interlocked.Increment(ref stateCalls); return state; }
            set { state = value; }
        }
        public bool Muted { get; set; }
        public float Volume { get; set; }
        public Display Display { get; set; }
        public string UserAgent, Cookie;
        public Info AudioTrackInfo = new Info(), SubtitleTrackInfo = new Info();
        public Stream StreamInfo = new Stream();
        public Settings DisplaySettings = new Settings();
        public event EventHandler<Event> PlaybackCompleted, ErrorOccurred, BufferingProgressChanged, PlaybackInterrupted, SubtitleUpdated;
        public void SetSource(MediaUriSource s) { }
        public void SetSubtitleOffset(int n) { }
        public void SetPlaybackRate(float n) { }
        public async Task PrepareAsync() { state = PlayerState.Preparing; if (Defer) await Prepared.Task; if (!Disposed) state = PlayerState.Ready; }
        public void Start() { Starts++; state = PlayerState.Playing; }
        public void Stop() { state = PlayerState.Ready; }
        public void Pause() { state = PlayerState.Paused; }
        public void Unprepare() { state = PlayerState.Idle; }
        public void Dispose() { Disposed = true; }
        public int GetPlayPosition()
        {
            Interlocked.Increment(ref positionCalls);
            if (FailPosition) throw new InvalidOperationException("GetPlayPosition InvalidOperation");
            return 1234;
        }
        public Task SetPlayPositionAsync(int ms, bool precise)
        {
            SeekCalls++;
            return SeekPending?.Task ?? Task.CompletedTask;
        }
    }
}
