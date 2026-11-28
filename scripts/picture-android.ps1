# The device picture check (VARIETY_TECH 10 and 12, trap 1): a phone renders a picture, the PNG is pulled, the PC renders
# the same picture at the phone's frame size, dp scale and safe insets, and tools\picture_compare.py compares the two.
# A phone once passed every other check while drawing no crowd at all (the OnePlus 12R, 2026-11-20): this catches that.
#   scripts\picture-android.ps1 -Serial moto|tablet|op12r|<serial> [-Picture concept] [-Against <picture>] [-Install]
#                               [-MaxDiff 4] [-Config dev]
# -Against renders another picture on the PC (to see the check fail). Exit 0 when the pictures agree.
param(
    [Parameter(Mandatory)][string]$Serial,
    [string]$Picture = 'concept',
    [string]$Against = '',
    [switch]$Install,
    [double]$MaxDiff = 4,  # good runs: 0.1 (tablet); a different picture: 11.6
    [ValidateSet('debug', 'dev')][string]$Config = 'dev',
    [int]$Frames = 120,
    [int]$TimeoutSeconds = 90
)
. "$PSScriptRoot\env.ps1"
if (-not $Against) { $Against = $Picture }

$Serial = Resolve-G2Serial $Serial
Assert-G2Device $Serial
$id = Get-G2DeviceId $Serial
$out = Join-Path $G2_ROOT 'captures\pictures'
New-Item -ItemType Directory -Force $out | Out-Null
$devPng = Join-Path $out "${Picture}_$id.png"
$pcPng = Join-Path $out "${Against}_pc_as_$id.png"
Remove-Item $devPng, $pcPng -ErrorAction SilentlyContinue
$name = "pic_$Picture.png"
$frameLine = $null
$lock = Enter-G2DeviceLock $Serial 'glowtide2-picture'
$awake = $null
try {
    if ($Install) {
        $apk = if ($env:G2_APK) { $env:G2_APK } else { Join-Path $G2_ROOT 'android\app\build\outputs\apk\dev\app-dev.apk' }
        & $G2_ADB -s $Serial install -r -t $apk | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "install failed on $Serial" }
    }
    if (-not (Wait-G2DeviceIdle $Serial -QuietSeconds 2 -TimeoutSeconds 120)) { throw "$Serial stayed busy" }
    Assert-G2Unlocked $Serial
    $awake = Start-G2KeepAwake $Serial
    $appPid = Start-G2App $Serial "--picture $Picture --frames $Frames --screenshot $name"
    if (-not $appPid) { throw "GLOWTIDE2 did not start on $Serial" }
    $deadline = (Get-Date).AddSeconds($TimeoutSeconds)
    $held = $false
    while ((Get-Date) -lt $deadline) {
        $log = @(& $G2_ADB -s $Serial logcat -d --pid=$appPid -s GLOWTIDE2:I)
        # The last frame line: the first can come before the window's insets are known.
        $fl = $log | Where-Object { $_ -match 'frame \d+x\d+ px, dp scale' } | Select-Object -Last 1
        if ($fl) { $frameLine = $fl }
        if ($log | Where-Object { $_ -match 'picture: holding frame' }) { $held = $true; break }
        if (-not (Get-G2Pid $Serial)) { break }
        Start-Sleep -Seconds 1
    }
    if (-not $held) { throw "the picture was not held on $Serial within $TimeoutSeconds s" }
    & $G2_ADB -s $Serial pull "/sdcard/Android/data/$G2_APP_ID/files/$name" $devPng | Out-Null
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $devPng)) { throw "could not pull $name from $Serial" }
    Stop-G2App $Serial
} finally {
    Stop-G2KeepAwake $awake
    Exit-G2DeviceLock $lock
}
if ("$frameLine" -notmatch 'frame (\d+)x(\d+) px, dp scale ([\d.]+), safe top ([\d.]+) bottom ([\d.]+) px') {
    Write-Host "[picture] no frame line in the app's log"; exit 1
}
$w, $h, $dp, $top, $bottom = $Matches[1], $Matches[2], [double]$Matches[3], [double]$Matches[4], [double]$Matches[5]
$safe = '{0:0.###},{1:0.###}' -f ($top / $dp), ($bottom / $dp)
$pcBuild = if ($env:G2_PC_BUILD) { $env:G2_PC_BUILD } else { Join-Path $G2_ROOT "build\desktop-$Config" }  # see simhash-android.ps1
$exe = Join-Path $pcBuild 'glowtide2.exe'
& $exe --picture $Against --silent --offscreen --res "${w}x$h" --dp-scale $dp --safe $safe --screenshot $pcPng --frames $Frames | Out-Null
if ($LASTEXITCODE -ne 0) { Write-Host "[picture] the PC render failed ($LASTEXITCODE)"; exit 1 }
Write-Host "[picture] $Picture on $id (${w}x$h, dp $dp, safe $safe dp) against the PC's $Against"
python -I -B (Join-Path $G2_ROOT 'tools\picture_compare.py') $devPng $pcPng --max-diff $MaxDiff
$code = $LASTEXITCODE
Write-Host ("[picture] {0} on {1}" -f $(if ($code -eq 0) { 'PASS' } else { 'FAIL' }), $id)
exit $code
