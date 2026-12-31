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
    static int prontos, inicios, ponto, amostras;
    static volatile string abertura;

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

    static void Setup(string tizenVersao, string dados = null)
    {
        lock (Queue) Queue.Clear();
        Player.All.Clear();
        Player.Defer = false;
        presos = 0;
        alvoPreso = -999;
        lentas = 0;
        buscou = 0;
        buscaFalhou = 0;
        prontos = inicios = amostras = 0;
        ponto = -999;
        abertura = null;
        video = new Video(() => new Display(), a => { lock (Queue) Queue.Enqueue(a); },
                          dados ?? Path.GetTempPath(), 1920, 1080, tizenVersao);
        VideoField("PrazoPararMs")?.SetValue(video, 150);
    }

    static void Open(string headers = null)
    {
        var p = Marshal.StringToHGlobalAnsi("https://test/movie");
        var h = Marshal.StringToHGlobalAnsi(headers);
        try { Entry("fAbrir", p, h, (uint)1); }
        finally { Marshal.FreeHGlobal(p); Marshal.FreeHGlobal(h); }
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

    static int Reading() => (int)((Delegate)VideoField("fPosLida").GetValue(video)).DynamicInvoke();

    static void AssertStartup(string marker, int duration, int target, bool reject = false)
    {
        Console.WriteLine("== opening " + marker + " duration " + duration);
        var dados = Directory.CreateTempSubdirectory("nuvio-tpk-startup-");
        Setup("6.5", dados.FullName);
        Player.Defer = true;
        Open("X-Nuvio-Start: " + marker);
        Wait(() => Player.All.Count == 1 && Player.All[0].RawState == PlayerState.Preparing);
        var p = Player.All[0];
        p.StreamInfo.Duration = duration;
        if (duration == 0) p.AudioTrackInfo.Count = 0;
        p.SeekPending = new TaskCompletionSource<bool>();
        Check(prontos == 0 && Reading() == -1, "no ready signal or position during prepare");
        p.Prepared.SetResult(true);
        if (target > 0)
        {
            Wait(() => p.SeekCalls == 1, "one seek in Ready");
            Check(prontos == 1 && p.SeekMs == target && !p.Precise && p.Starts == 0,
                  "saved point calculated from real duration before Start");
            Check(Reading() == -1 && inicios == 0 && abertura == null, "Ready is not a clock sample or Start");
            if (reject) p.SeekPending.SetException(new InvalidOperationException("refused"));
            else p.SeekPending.SetResult(true);
        }
        Wait(() => abertura != null, "startup timing received");
        Check(abertura != null && abertura.Contains("prepare_ms=") && abertura.Contains("metadata_ms=") &&
              abertura.Contains("open_to_start_ms=") && abertura.Contains("frame=unconfirmed"),
              "Start is measured separately, without claiming a rendered picture");
        Check(p.Starts == 1 && p.SeekCalls == (target > 0 ? 1 : 0), "no duplicate Start or seek");
        Check(p.StreamInfo.AudioQueries == 1, "audio properties read once, including absent track list");
        Check(File.Exists(Path.Combine(dados.FullName, "tpk-host.log")) == reject,
              "only errors append to the host file during startup");
        Check(inicios == 1 && ponto == (reject ? -1 : target), "saved point acknowledged or delegated to app");
        Check(Reading() == -1 && amostras == 0 && p.PositionCalls == 0, "target not published as a reading");
        InvokeLerTique();
        Check(Reading() == 1234 && amostras == 1, "first real poll publishes the firmware time");
        CloseSession();
        Check(Reading() == -1, "old reading invalidated on close");
        dados.Delete(true);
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
        Check(Reading() == -1, "legacy polled position discarded during seek");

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
            if (t == 1) Interlocked.Increment(ref prontos);
            if (t == 15) { ponto = a; Interlocked.Increment(ref inicios); }
            if (t == 9) { alvoPreso = a; Interlocked.Increment(ref presos); }
            if (t == 10) Interlocked.Increment(ref lentas);
            if (t == 11) Interlocked.Increment(ref buscou);
            if (t == 12) Interlocked.Increment(ref buscaFalhou);
        };
        NvVid.LogNativo = s => { if (s.Contains("open_to_start_ms=")) abertura = s; };
        NvVid.Faixa = (a, b, c) => { };
        NvVid.FaixasFim = (a, b) => { };
        NvVid.Legenda = (t, d) => { };
        NvVid.Posicao = (m, mot, c, n) => Interlocked.Increment(ref amostras);
        NvVid.Suspenso = _ => { };
        NvVid.Voltou = () => { };

        TestVersionParser();
        AssertStartup("pct=4000,120000", 5400000, 2160000);
        AssertStartup("pct=400,120000", 6428448, 257137, true);
        AssertStartup("pct=200,120000", 6000000, -1);
        AssertStartup("pct=100,120000", 12000100, 120001);
        AssertStartup("pct=4000,120000", 0, -1);
        AssertStartup("31000", 0, 31000);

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
    public class Info { public int Count = 1; public int Selected { get; set; } public int GetCount() => Count; public string GetLanguageCode(int i) => "eng"; }
    public class Props { public int Channels = 2, SampleRate = 48000, Fps = 24, BitRate = 4200000; public Props Size => this; public int Width = 1920, Height = 1080; }
    public class Stream
    {
        public int Duration = 60000, AudioQueries;
        public string GetVideoCodec() => "H264";
        public string GetAudioCodec() => "AAC";
        public int GetDuration() => Duration;
        public Props GetVideoProperties() => new Props();
        public Props GetAudioProperties() { AudioQueries++; return new Props(); }
    }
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
        public int Starts, SeekCalls, SeekMs;
        public bool Precise;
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
            SeekMs = ms; Precise = precise;
            Interlocked.Increment(ref SeekCalls);
            return SeekPending?.Task ?? Task.CompletedTask;
        }
    }
}
