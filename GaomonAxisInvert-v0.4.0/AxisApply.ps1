[CmdletBinding()]
param(
    [int]$X = 0,
    [int]$Y = 0,
    [switch]$NoRestart
)

$ErrorActionPreference = 'Stop'
$configPath = Join-Path $env:APPDATA 'GAOMON\data\EKeySetting.dt'
if (-not (Test-Path -LiteralPath $configPath)) {
    exit 0
}

function Find-ObjectStart([string]$Text, [int]$Position) {
    $depth = 0
    for ($index = $Position; $index -ge 0; --$index) {
        $character = $Text[$index]
        if ($character -eq '}') {
            ++$depth
        } elseif ($character -eq '{') {
            if ($depth -eq 0) {
                return $index
            }
            --$depth
        }
    }
    return -1
}

function Find-ObjectEnd([string]$Text, [int]$Start) {
    $depth = 0
    $inString = $false
    $escaped = $false
    for ($index = $Start; $index -lt $Text.Length; ++$index) {
        $character = $Text[$index]
        if ($inString) {
            if ($escaped) {
                $escaped = $false
            } elseif ($character -eq '\') {
                $escaped = $true
            } elseif ($character -eq '"') {
                $inString = $false
            }
            continue
        }
        if ($character -eq '"') {
            $inString = $true
        } elseif ($character -eq '{') {
            ++$depth
        } elseif ($character -eq '}') {
            --$depth
            if ($depth -eq 0) {
                return $index
            }
        }
    }
    return -1
}

function Read-MappingValue(
    [string]$Block,
    [string]$Name,
    [double]$Default
) {
    $match = [regex]::Match(
        $Block,
        '"' + [regex]::Escape($Name) + '"\s*:\s*(-?[0-9]+(?:\.[0-9]+)?)'
    )
    if ($match.Success) {
        return [double]::Parse(
            $match.Groups[1].Value,
            [Globalization.CultureInfo]::InvariantCulture
        )
    }
    return $Default
}

function Set-MappingValue(
    [string]$Block,
    [string]$Name,
    [double]$Value
) {
    $number = $Value.ToString(
        '0.0################',
        [Globalization.CultureInfo]::InvariantCulture
    )
    $pattern =
        '("' + [regex]::Escape($Name) + '"\s*:\s*)-?[0-9]+(?:\.[0-9]+)?'
    return [regex]::Replace($Block, $pattern, '${1}' + $number)
}

$mutex = New-Object Threading.Mutex($false, 'Local\GaomonAxisApplyConfig')
$acquired = $false
try {
    $acquired = $mutex.WaitOne(5000)
    if (-not $acquired) {
        exit 2
    }

    $text = [IO.File]::ReadAllText($configPath, [Text.Encoding]::UTF8)
    $anchor = $text.IndexOf('"MaxPressSensitivity"')
    if ($anchor -lt 0) {
        $anchor = $text.IndexOf('"Ctr0X"')
    }
    if ($anchor -lt 0) {
        exit 3
    }

    $objectStart = Find-ObjectStart $text $anchor
    $objectEnd = if ($objectStart -ge 0) {
        Find-ObjectEnd $text $objectStart
    } else {
        -1
    }
    if ($objectStart -lt 0 -or $objectEnd -lt 0) {
        exit 4
    }

    $block = $text.Substring(
        $objectStart, $objectEnd - $objectStart + 1)
    $left = Read-MappingValue $block 'ScreenMapAreaLeft' 0.0
    $top = Read-MappingValue $block 'ScreenMapAreaTop' 0.0
    $right = Read-MappingValue $block 'ScreenMapAreaRight' 1.0
    $bottom = Read-MappingValue $block 'ScreenMapAreaBottom' 1.0
    $changed = $block -notmatch '"ScreenMapAreaLeft"\s*:'

    $xInverted = $left -gt $right
    if ($xInverted -ne ($X -ne 0)) {
        $temporary = $left
        $left = $right
        $right = $temporary
        $changed = $true
    }

    $yInverted = $top -gt $bottom
    if ($yInverted -ne ($Y -ne 0)) {
        $temporary = $top
        $top = $bottom
        $bottom = $temporary
        $changed = $true
    }

    if (-not $changed) {
        exit 0
    }

    $block = Set-MappingValue $block 'ScreenMapAreaLeft' $left
    $block = Set-MappingValue $block 'ScreenMapAreaTop' $top
    $block = Set-MappingValue $block 'ScreenMapAreaRight' $right
    $block = Set-MappingValue $block 'ScreenMapAreaBottom' $bottom

    if ($block -notmatch '"ScreenMapAreaLeft"\s*:') {
        $insert = ',"ScreenMapAreaLeft":0.0,' +
            '"ScreenMapAreaTop":0.0,' +
            '"ScreenMapAreaRight":1.0,' +
            '"ScreenMapAreaBottom":1.0'
        $block = $block.Insert($block.Length - 1, $insert)
        $block = Set-MappingValue $block 'ScreenMapAreaLeft' $left
        $block = Set-MappingValue $block 'ScreenMapAreaTop' $top
        $block = Set-MappingValue $block 'ScreenMapAreaRight' $right
        $block = Set-MappingValue $block 'ScreenMapAreaBottom' $bottom
    }

    $output = $text.Substring(0, $objectStart) + $block +
        $text.Substring($objectEnd + 1)
    [IO.File]::WriteAllText(
        $configPath, $output, (New-Object Text.UTF8Encoding($false)))

    if (-not $NoRestart) {
        Start-Sleep -Milliseconds 200
        Get-Process TabletDriver -ErrorAction SilentlyContinue |
            Stop-Process -Force
    }
} finally {
    if ($acquired) {
        $mutex.ReleaseMutex()
    }
    $mutex.Dispose()
}
