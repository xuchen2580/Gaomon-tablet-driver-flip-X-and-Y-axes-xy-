[CmdletBinding()]
param(
    [string]$DriverPath = (Join-Path $env:APPDATA 'GaomonTablet'),
    [switch]$NoRestart
)

$ErrorActionPreference = 'Stop'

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
$configDir = Join-Path $env:APPDATA 'GAOMON\data'
$marker = Join-Path $configDir 'GaomonAxisInvert.installed'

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

if (Test-Path -LiteralPath (Join-Path $appDir 'AxisApply.ps1')) {
    & powershell.exe -NoProfile -ExecutionPolicy Bypass `
        -File (Join-Path $appDir 'AxisApply.ps1') `
        -X 0 -Y 0 -NoRestart
}

$restoreFiles = @(
    @{ Target = Join-Path $appDir 'Inject.dll'; Backup = Join-Path $appDir 'Inject_original.dll' },
    @{ Target = Join-Path $appDir 'DuiLib.dll'; Backup = Join-Path $appDir 'DuiLib_original.dll' },
    @{ Target = Join-Path $appDir 'x86\wintab32.dll'; Backup = Join-Path $appDir 'x86\wintab32_original.dll' },
    @{ Target = Join-Path $appDir 'x64\wintab32.dll'; Backup = Join-Path $appDir 'x64\wintab32_original.dll' },
    @{ Target = 'C:\Windows\SysWOW64\wintab32.dll'; Backup = 'C:\Windows\SysWOW64\wintab32_original.dll' },
    @{ Target = 'C:\Windows\System32\wintab32.dll'; Backup = 'C:\Windows\System32\wintab32_original.dll' }
)
foreach ($item in $restoreFiles) {
    if (Test-Path -LiteralPath $item.Backup) {
        Copy-Item -LiteralPath $item.Backup -Destination $item.Target -Force
    }
}

$qtApps = New-Object System.Collections.Generic.List[string]
if (Test-Path -LiteralPath $marker) {
    Get-Content -LiteralPath $marker -Encoding UTF8 |
        Where-Object { $_ -like 'qt=*' } |
        ForEach-Object { $qtApps.Add($_.Substring(3)) }
}
foreach ($qtApp in ($qtApps | Select-Object -Unique)) {
    $plugin = Join-Path $qtApp 'plugins\platforms\qwindows.dll'
    $pluginBackup = Join-Path $qtApp 'plugins\platforms\qwindows_original.dll'
    if (Test-Path -LiteralPath $pluginBackup) {
        try {
            Copy-Item -LiteralPath $pluginBackup -Destination $plugin -Force
        } catch {
            Write-Warning "无法立即恢复该软件的 Qt 插件：$plugin"
        }
    }
}

foreach ($file in @(
    'XAxisMapInvert.cfg',
    'YAxisMapInvert.cfg',
    'XAxisInvert.cfg',
    'YAxisInvert.cfg'
)) {
    $path = Join-Path $configDir $file
    if (Test-Path -LiteralPath $path) {
        [IO.File]::WriteAllText($path, '0', [Text.Encoding]::ASCII)
    }
}

foreach ($name in @(
    'AxisApply.ps1',
    'GaomonAxisHook32.dll',
    'GaomonAxisHook64.dll',
    'AxisHook32.dll',
    'AxisHook64.dll',
    'AxisHookAgent32.exe',
    'AxisHookAgent64.exe',
    'YAxisOverlay.exe'
)) {
    $path = Join-Path $appDir $name
    if (Test-Path -LiteralPath $path) {
        try {
            Remove-Item -LiteralPath $path -Force
        } catch {
            Write-Warning "文件正被其他程序加载，退出相关程序后可删除：$path"
        }
    }
}

if (-not $NoRestart -and (Test-Path -LiteralPath $gaomonExe)) {
    Start-Process -FilePath $gaomonExe -WorkingDirectory $appDir -WindowStyle Hidden
}

Write-Host '卸载完成，Gaomon 原始文件和设备映射已经恢复。'
