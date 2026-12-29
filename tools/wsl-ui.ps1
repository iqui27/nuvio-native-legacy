param(
    [Parameter(Position = 0, Mandatory = $true)]
    [ValidateSet('doctor', 'build', 'run', 'key', 'capture')]
    [string]$Command,
    [switch]$Integration,
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$UiArguments
)
# Run all preview commands in the same Linux distro/user, including /tmp mailboxes.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$properties = Join-Path $root 'local.properties'
if ($Integration) {
    $root = Join-Path $root 'build\integration-source\checkout'
    if (-not (Test-Path (Join-Path $root 'src\main.c'))) { throw 'Snapshot de integracao ausente.' }
}
$wsl = Join-Path $env:ProgramFiles 'WSL\wsl.exe'
if (-not (Test-Path $wsl)) { throw 'WSL ausente. Instale o WSL e prepare a distribuicao Nuvio-UI.' }
# wsl.exe's argument bridge consumes unquoted backslashes; use Windows forward slashes.
$root = $root.Replace('\', '/')
$properties = $properties.Replace('\', '/')
$resolved = & $wsl -d Nuvio-UI -u nuvio -- wslpath -u $properties
if ($LASTEXITCODE -ne 0 -or -not $resolved) { throw 'Falha ao resolver local.properties no WSL.' }
$linuxProperties = $resolved.Trim()
# Mesa can otherwise select llvmpipe (CPU rendering), even with /dev/dxg present.
& $wsl -d Nuvio-UI -u nuvio --cd $root -- env "NUVIO_PROPERTIES=$linuxProperties" MESA_LOADER_DRIVER_OVERRIDE=d3d12 GALLIUM_DRIVER=d3d12 MESA_D3D12_DEFAULT_ADAPTER_NAME=NVIDIA python3 tools/ui-review.py --target desktop $Command @UiArguments
exit $LASTEXITCODE
