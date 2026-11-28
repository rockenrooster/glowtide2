# A screenshot of the panel (adb screencap), only while GLOWTIDE2 is in front (PLAN 3.3).
#   scripts\capture-android.ps1 -Serial <name|serial> [-Out captures\device\x.png] [-Small]
param(
    [Parameter(Mandatory)][string]$Serial,
    [string]$Out = '',
    [switch]$Small
)
. "$PSScriptRoot\env.ps1"
$Serial = Resolve-G2Serial $Serial
Assert-G2Device $Serial
$fg = Get-G2ForegroundPackage $Serial
if ($fg -ne $G2_APP_ID) { throw "GLOWTIDE2 is not in front on $Serial ($fg): no capture" }
if (-not $Out) { $Out = Join-Path $G2_ROOT "captures\device\$(Get-G2DeviceId $Serial)_$(Get-Date -Format 'yyyyMMdd_HHmmss').png" }
New-Item -ItemType Directory -Force (Split-Path -Parent $Out) | Out-Null
cmd /c "`"$G2_ADB`" -s $Serial exec-out screencap -p > `"$Out`""
Write-Host "[capture] $Out"
if ($Small) { python -I -B (Join-Path $G2_ROOT 'tools\shrink_png.py') $Out }
