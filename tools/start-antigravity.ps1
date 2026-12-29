# Open an interactive Antigravity session for this checkout with Remote Control.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$cli = Get-Command agy.exe -ErrorAction SilentlyContinue
if ($cli) {
    $executable = $cli.Source
} else {
    $executable = Get-ChildItem "$env:LOCALAPPDATA/Microsoft/WinGet/Packages/Google.AntigravityCLI*" -Filter '*.exe' -Recurse -ErrorAction SilentlyContinue |
        Select-Object -First 1 -ExpandProperty FullName
}
if (-not $executable) { throw 'Antigravity CLI ausente. Instale Google.AntigravityCLI pelo WinGet.' }
# Refresh variables installed during setup, even in a terminal opened earlier.
foreach ($name in @('JAVA_HOME', 'ANDROID_HOME', 'ANDROID_SDK_ROOT')) {
    $value = [Environment]::GetEnvironmentVariable($name, 'User')
    if ($value) { Set-Item "Env:$name" $value }
}
if ($env:JAVA_HOME) { $env:Path = "$env:JAVA_HOME\bin;" + $env:Path }
if ($env:ANDROID_HOME) { $env:Path = "$env:ANDROID_HOME\platform-tools;" + $env:Path }
Set-Location $root
& $executable --remote-control
exit $LASTEXITCODE
