[CmdletBinding()]
param(
    [string]$GaomonTabletPath = (Join-Path $env:APPDATA 'GaomonTablet\GaomonTablet.exe')
)

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $root 'build'
$binDir = Join-Path $root 'bin'
$commonDir = Join-Path $root 'src\common'
New-Item -ItemType Directory -Path $buildDir, $binDir -Force | Out-Null

if (-not (Test-Path -LiteralPath $GaomonTabletPath)) {
    throw "GaomonTablet.exe not found: $GaomonTabletPath"
}

function Invoke-Zig {
    param([string[]]$Arguments)
    & python -m ziglang @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "zig failed with exit code $LASTEXITCODE"
    }
}

& python (Join-Path $root 'src\tools\gen_duilib_def.py') `
    $GaomonTabletPath `
    (Join-Path $buildDir 'duilib_proxy.def')
if ($LASTEXITCODE -ne 0) {
    throw 'Failed to generate DuiLib export forwarding list.'
}

Invoke-Zig @(
    'cc', '-target', 'x86-windows-gnu', '-shared', '-O2', '-I', $commonDir,
    (Join-Path $root 'src\ui\duilib_proxy.c'),
    (Join-Path $root 'src\ui\yaxis_subclass.c'),
    (Join-Path $buildDir 'duilib_proxy.def'),
    '-luser32', '-lgdi32', '-lcomctl32',
    '-o', (Join-Path $binDir 'duilib_y_x86.dll')
)

Get-ChildItem $binDir -File |
    Where-Object {
        $_.Name -ne 'duilib_y_x86.dll'
    } |
    Remove-Item -Force

Get-ChildItem $binDir -File | Select-Object Name, Length
