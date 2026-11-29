[CmdletBinding()]
param(
    [string]$DriverPath = (Join-Path $env:APPDATA 'GaomonTablet'),
    [switch]$NoRestart
)

$ErrorActionPreference = 'Stop'

$binDir = Join-Path $PSScriptRoot 'bin'
$configDir = Join-Path $env:APPDATA 'GAOMON\data'
$xMapConfig = Join-Path $configDir 'XAxisMapInvert.cfg'
$yMapConfig = Join-Path $configDir 'YAxisMapInvert.cfg'

$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = New-Object Security.Principal.WindowsPrincipal($identity)
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    $arguments = @(
        '-NoProfile'
        '-ExecutionPolicy', 'Bypass'
        '-File', "`"$PSCommandPath`""
        '-DriverPath', "`"$DriverPath`""
    )
    if ($NoRestart) {
        $arguments += '-NoRestart'
    }
    $process = Start-Process powershell.exe -Verb RunAs -Wait -PassThru `
        -ArgumentList $arguments
    exit $process.ExitCode
}

$appDir = (Resolve-Path -LiteralPath $DriverPath).Path
$gaomonExe = Join-Path $appDir 'GaomonTablet.exe'
if (-not (Test-Path -LiteralPath $gaomonExe)) {
    throw "在以下目录中没有找到 GaomonTablet.exe：$appDir"
}

$required = @(
    (Join-Path $binDir 'duilib_y_x86.dll'),
    (Join-Path $PSScriptRoot 'AxisApply.ps1')
)
foreach ($file in $required) {
    if (-not (Test-Path -LiteralPath $file)) {
        throw "安装包缺少文件：$file"
    }
}

$marker = Join-Path $configDir 'GaomonAxisInvert.installed'
$oldQtApps = @()
if (Test-Path -LiteralPath $marker) {
    $oldQtApps = @(
        Get-Content -LiteralPath $marker -ErrorAction SilentlyContinue |
            ForEach-Object {
                if ($_ -match '^qt=(.+)$') {
                    $Matches[1]
                }
            }
    )
}

foreach ($taskName in @(
    'GaomonAxisInvert.GlobalInput',
    'GaomonAxisInvert.GlobalInput64',
    'GaomonAxisInvert.GlobalInput32'
)) {
    Unregister-ScheduledTask `
        -TaskName $taskName -Confirm:$false -ErrorAction SilentlyContinue
}

$processes = Get-Process | Where-Object {
    $_.ProcessName -match '^(GaomonTablet|TabletDriver|TabletServer|YAxisOverlay|AxisHookAgent32|AxisHookAgent64)$'
}
if ($processes) {
    $processes | Stop-Process -Force
    Start-Sleep -Milliseconds 900
}

function Backup-OriginalFile {
    param(
        [Parameter(Mandatory)] [string]$Path,
        [Parameter(Mandatory)] [string]$Backup,
        [Parameter(Mandatory)] [string]$Proxy
    )

    if (Test-Path -LiteralPath $Backup) {
        return
    }
    if (-not (Test-Path -LiteralPath $Path)) {
        return
    }
    $currentHash = (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
    $proxyHash = (Get-FileHash -LiteralPath $Proxy -Algorithm SHA256).Hash
    if ($currentHash -eq $proxyHash) {
        throw "检测到文件已被修改，但找不到原始备份：$Path"
    }
    Copy-Item -LiteralPath $Path -Destination $Backup
}

$duilib = Join-Path $appDir 'DuiLib.dll'
$duilibBackup = Join-Path $appDir 'DuiLib_original.dll'
$newDuiLib = Join-Path $binDir 'duilib_y_x86.dll'
Backup-OriginalFile $duilib $duilibBackup $newDuiLib

$legacyRestores = @(
    @{ Target = Join-Path $appDir 'Inject.dll'; Backup = Join-Path $appDir 'Inject_original.dll' },
    @{ Target = Join-Path $appDir 'x86\wintab32.dll'; Backup = Join-Path $appDir 'x86\wintab32_original.dll' },
    @{ Target = Join-Path $appDir 'x64\wintab32.dll'; Backup = Join-Path $appDir 'x64\wintab32_original.dll' },
    @{ Target = 'C:\Windows\SysWOW64\wintab32.dll'; Backup = 'C:\Windows\SysWOW64\wintab32_original.dll' },
    @{ Target = 'C:\Windows\System32\wintab32.dll'; Backup = 'C:\Windows\System32\wintab32_original.dll' }
)
foreach ($item in $legacyRestores) {
    if (Test-Path -LiteralPath $item.Backup) {
        Copy-Item -LiteralPath $item.Backup -Destination $item.Target -Force
    }
}

foreach ($qtApp in $oldQtApps) {
    $plugin = Join-Path $qtApp 'plugins\platforms\qwindows.dll'
    $pluginBackup = Join-Path $qtApp 'plugins\platforms\qwindows_original.dll'
    if (Test-Path -LiteralPath $pluginBackup) {
        try {
            Copy-Item -LiteralPath $pluginBackup -Destination $plugin -Force
        } catch {
            Write-Warning "无法立即恢复旧版单软件文件：$plugin"
        }
    }
}

foreach ($name in @(
    'AxisHook32.dll',
    'AxisHook64.dll',
    'GaomonAxisHook32.dll',
    'GaomonAxisHook64.dll',
    'AxisHookAgent32.exe',
    'AxisHookAgent64.exe'
)) {
    $path = Join-Path $appDir $name
    if (Test-Path -LiteralPath $path) {
        try {
            Remove-Item -LiteralPath $path -Force
        } catch {
            Write-Warning "旧版后台组件正被其他程序加载，将在其退出后可删除：$path"
        }
    }
}

Copy-Item -LiteralPath $newDuiLib -Destination $duilib -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'AxisApply.ps1') `
    -Destination (Join-Path $appDir 'AxisApply.ps1') -Force

New-Item -ItemType Directory -Path $configDir -Force | Out-Null
foreach ($file in @(
    'XAxisMapInvert.cfg',
    'YAxisMapInvert.cfg',
    'XAxisInvert.cfg',
    'YAxisInvert.cfg'
)) {
    $path = Join-Path $configDir $file
    if (-not (Test-Path -LiteralPath $path)) {
        [IO.File]::WriteAllText($path, '0', [Text.Encoding]::ASCII)
    }
}

# Neutralize hooks left loaded by an older package in still-running programs.
[IO.File]::WriteAllText(
    (Join-Path $configDir 'XAxisInvert.cfg'), '0', [Text.Encoding]::ASCII)
[IO.File]::WriteAllText(
    (Join-Path $configDir 'YAxisInvert.cfg'), '0', [Text.Encoding]::ASCII)

$x = (Get-Content -LiteralPath $xMapConfig -Raw).Trim() -eq '1'
$y = (Get-Content -LiteralPath $yMapConfig -Raw).Trim() -eq '1'
& powershell.exe -NoProfile -ExecutionPolicy Bypass `
    -File (Join-Path $appDir 'AxisApply.ps1') `
    -X ([int]$x) -Y ([int]$y) -NoRestart

@(
    'version=0.4.0'
    'mode=device-mapping'
    "driver=$appDir"
) | Set-Content -LiteralPath $marker -Encoding UTF8

if (-not $NoRestart) {
    Start-Process -FilePath $gaomonExe -WorkingDirectory $appDir -WindowStyle Hidden
}

Write-Host '安装完成。'
Write-Host '请打开 GaomonTablet > 数位笔 > 高级设置，在弹窗顶部切换 X/Y 反转。'
Write-Host '反转现在由 Gaomon 设备映射层执行，不依赖应用窗口或前台状态。'
