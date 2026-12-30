param(
    [Parameter(Mandatory)][string]$AppDir,
    [string]$OutputRoot = [IO.Path]::GetTempPath()
)
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path -LiteralPath (Join-Path $AppDir 'Nuvio.exe')).Path
$run = Join-Path (Resolve-Path -LiteralPath $OutputRoot).Path ("nuvio-windows-" + [guid]::NewGuid().ToString('N'))
$data = (New-Item -ItemType Directory -Path "$run\data" -Force).FullName
$log = "$run\boot.log"
Write-Output "Windows smoke $run"

if (-not ('NuvioTestWindow' -as [type])) {
    Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class NuvioTestWindow {
    [DllImport("user32.dll", CharSet=CharSet.Unicode)]
    static extern IntPtr FindWindowEx(IntPtr parent, IntPtr previous, string name, string title);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window, out int process);
    [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr window);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr window, int message, int key, int flags);
    [StructLayout(LayoutKind.Sequential)] struct Rect { public int left, top, right, bottom; }
    [StructLayout(LayoutKind.Sequential)] struct MonitorInfo { public int size; public Rect screen, work; public int flags; }
    [DllImport("user32.dll")] static extern IntPtr MonitorFromWindow(IntPtr window, int flags);
    [DllImport("user32.dll")] static extern bool GetMonitorInfo(IntPtr monitor, ref MonitorInfo info);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr window, out Rect bounds);
    public static bool FitsWorkArea(IntPtr window) {
        MonitorInfo monitor = new MonitorInfo();
        monitor.size = Marshal.SizeOf(monitor);
        Rect bounds;
        if (!GetMonitorInfo(MonitorFromWindow(window, 2), ref monitor) || !GetWindowRect(window, out bounds))
            throw new InvalidOperationException("Cannot read the Windows work area");
        return bounds.left >= monitor.work.left && bounds.top >= monitor.work.top &&
               bounds.right <= monitor.work.right && bounds.bottom <= monitor.work.bottom;
    }
    public static IntPtr Find(int process) {
        IntPtr window = IntPtr.Zero;
        while ((window = FindWindowEx(IntPtr.Zero, window, null, "Nuvio")) != IntPtr.Zero) {
            int owner;
            GetWindowThreadProcessId(window, out owner);
            if (owner == process) return window;
        }
        return IntPtr.Zero;
    }
}
'@
}

function Wait-Nuvio([scriptblock]$Condition, [string]$Step) {
    $deadline = [DateTime]::UtcNow.AddSeconds(30)
    while (-not (& $Condition)) {
        if ($app.HasExited -or [DateTime]::UtcNow -ge $deadline) { throw "Failed at $Step. Check $log" }
        Start-Sleep -Milliseconds 80
    }
}

function Send-Nuvio([string]$Command, [string]$File = 'nuvio-key') {
    $request = "$run\$File"
    [IO.File]::WriteAllText($request, "$Command`n")
    Wait-Nuvio { (Get-Item -LiteralPath $request).Length -eq 0 } $Command
    Start-Sleep -Milliseconds 650
}

function Save-NuvioFrame([string]$Name, [int]$Width) {
    $frame = "$run\nuvio-shot.bmp"
    Send-Nuvio '1' 'nuvio-shot-req'
    Wait-Nuvio { Test-Path -LiteralPath $frame } $Name
    $image = [Drawing.Bitmap]::FromFile($frame)
    try {
        if ([Math]::Abs($image.Width - $Width * $dpi / 96) -gt 1 -or
            [Math]::Abs($image.Height - 800 * $dpi / 96) -gt 1) {
            throw "Incorrect drawable for $Width x 800 at $dpi DPI"
        }
        if ($Name -in 'empty','query') {
            $scale = $dpi / 96
            $bounds = [Drawing.Rectangle]::FromLTRB(300 * $scale, 40 * $scale, 600 * $scale, 96 * $scale)
            $field = $image.Clone($bounds, $image.PixelFormat)
            try { $field.Save("$run\$Name.png", [Drawing.Imaging.ImageFormat]::Png) }
            finally { $field.Dispose() }
        }
        Write-Output "$Name $($image.Width)x$($image.Height) at $dpi DPI"
    } finally { $image.Dispose() }
    Move-Item -LiteralPath $frame -Destination "$run\$Name.bmp"
}

Add-Type -AssemblyName System.Drawing
foreach ($version in 'guia','11','12','13','131','132','133','134','139','14-celebracao','142','150',
                     '152-ui','160-ui','170-ui','172-ui','174-ui','180-ui','20-guia','201','202','203',
                     '204','205','206','207','208','210') {
    [IO.File]::WriteAllText("$data\novidades-$version.txt", "1`n")
}
foreach ($notice in 'salvos-intro','aviso-log','recintro-social') {
    [IO.File]::WriteAllText("$data\$notice.txt", "1`n")
}
[IO.File]::WriteAllText("$data\dicas-controle-205.txt", "2.1`n")
[IO.File]::WriteAllText("$data\diagnostico-otimizacao-intro.cfg", "versao=1`n")
$start = [Diagnostics.ProcessStartInfo]::new($exe)
$start.WorkingDirectory = Split-Path $exe
$start.UseShellExecute = $false
$start.EnvironmentVariables['NUVIO_UI_PREVIEW'] = '1'
$start.EnvironmentVariables['NV_CAPTURA'] = '1'
$start.EnvironmentVariables['NV_CAPTURA_DIR'] = $run
$start.EnvironmentVariables['NUVIO_DADOS'] = $data
$start.EnvironmentVariables['NUVIO_LOG'] = $log
$app = [Diagnostics.Process]::Start($start)
try {
    Wait-Nuvio { (Test-Path $log) -and (Select-String -Quiet -Path $log -SimpleMatch 'primeiro quadro na tela') } 'startup'
    $window = [NuvioTestWindow]::Find($app.Id)
    if ($window -eq [IntPtr]::Zero) { throw 'Missing SDL window' }
    $dpi = [NuvioTestWindow]::GetDpiForWindow($window)
    if (-not [NuvioTestWindow]::FitsWorkArea($window)) { throw 'Initial window extends beyond the work area' }
    foreach ($width in 999,1000,1280) {
        Send-Nuvio "janela:$width,800"
        Save-NuvioFrame "width-$width" $width
        $mode = if ($width -lt 1000) { 'mobile' } else { 'tv' }
        $lastLayout = Select-String -Path $log -SimpleMatch '[interface] modo=' | Select-Object -Last 1
        if ($lastLayout.Line -notlike "*modo=$mode *") { throw "Wrong layout at $width points" }
    }
    Send-Nuvio 'clicar:1100,21'
    Save-NuvioFrame 'empty' 1280
    Send-Nuvio 'input:Windows'
    Save-NuvioFrame 'query' 1280
    if ((Get-FileHash "$run\empty.png").Hash -eq (Get-FileHash "$run\query.png").Hash) {
        throw 'Query did not change the rendered search screen'
    }
    Send-Nuvio 'clicar:24,21'
    Wait-Nuvio { (Test-Path "$data\desktop-sidebar.txt") -and (Get-Content "$data\desktop-sidebar.txt") -eq '1' } 'sidebar'
} finally {
    if (-not $app.HasExited) {
        $window = [NuvioTestWindow]::Find($app.Id)
        if ($window -ne [IntPtr]::Zero) { [void][NuvioTestWindow]::PostMessage($window, 16, 0, 0) }
        if (-not $app.WaitForExit(8000)) { $app.Kill(); throw 'App did not close normally' }
    }
}
if ($app.ExitCode -ne 0) { throw "Exit code $($app.ExitCode)" }
Write-Output 'PASS Windows Desktop DPI, layout, search, sidebar and shutdown'
