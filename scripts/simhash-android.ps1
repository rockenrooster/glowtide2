# Determinism across machines (TECH_SPEC 4.2): the device's hashes after 30 s of the greedy bot on fifteen levels from 1
# to 600 (--scenario sim_hash, Game::runHashes: "[hash] level N <hex>" under the G2SIM tag) against the PC's
# (glowtide2_headless --sim determinism prints the same runs). Exit 0 when every one is equal.
#   scripts\simhash-android.ps1 -Serial moto|tablet|op12r|<serial> [-Install] [-Config dev]
param(
    [Parameter(Mandatory)][string]$Serial,
    [switch]$Install,
    [ValidateSet('debug', 'dev')][string]$Config = 'dev',
    [int]$TimeoutSeconds = 900
)
. "$PSScriptRoot\env.ps1"
# G2_PC_BUILD: a frozen copy of a desktop build folder, so a phone is checked against the build its APK came from while
# the source moves on.
$pcBuild = if ($env:G2_PC_BUILD) { $env:G2_PC_BUILD } else { Join-Path $G2_ROOT "build\desktop-$Config" }
$headless = Join-Path $pcBuild 'glowtide2_headless.exe'
$pcHash = @{}
$levels = @()  # in the PC's order
foreach ($l in @(& $headless --sim determinism)) { if ($l -match '\[hash\] level\s+(\d+) ([0-9a-f]+)') { $pcHash[[int]$Matches[1]] = $Matches[2]; $levels += [int]$Matches[1] } }
if (-not $levels.Count) { throw "no PC hashes from $headless" }
$Serial = Resolve-G2Serial $Serial
Assert-G2Device $Serial
$lock = Enter-G2DeviceLock $Serial 'glowtide2-simhash'
$awake = $null
$log = @()
try {
    if ($Install) {
        $apk = if ($env:G2_APK) { $env:G2_APK } else { Join-Path $G2_ROOT 'android\app\build\outputs\apk\dev\app-dev.apk' }
        & $G2_ADB -s $Serial install -r -t $apk | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "install failed on $Serial" }
    }
    if (-not (Wait-G2DeviceIdle $Serial -QuietSeconds 2 -TimeoutSeconds 120)) { throw "$Serial stayed busy" }
    Assert-G2Unlocked $Serial
    $awake = Start-G2KeepAwake $Serial
    $appPid = Start-G2App $Serial '--scenario sim_hash'
    if (-not $appPid) { throw "GLOWTIDE2 did not start on $Serial" }
    $deadline = (Get-Date).AddSeconds($TimeoutSeconds)
    while ((Get-Date) -lt $deadline) {
        $log = @(& $G2_ADB -s $Serial logcat -d --pid=$appPid -s G2SIM:I)
        if (@($log | Where-Object { $_ -match '\[hash\] level\s+\d+ [0-9a-f]+' }).Count -ge $levels.Count) { break }
        if (-not (Get-G2Pid $Serial)) { Start-Sleep -Seconds 1; $log = @(& $G2_ADB -s $Serial logcat -d --pid=$appPid -s G2SIM:I); break }
        Start-Sleep -Seconds 2
    }
    Stop-G2App $Serial
} finally {
    Stop-G2KeepAwake $awake
    Exit-G2DeviceLock $lock
}
$phone = @{}
foreach ($l in $log) { if ($l -match '\[hash\] level\s+(\d+) ([0-9a-f]+)') { $phone[[int]$Matches[1]] = $Matches[2] } }
$bad = 0
foreach ($lv in $levels) {
    $ok = $phone.ContainsKey($lv) -and $phone[$lv] -eq $pcHash[$lv]
    if (-not $ok) { ++$bad }
    Write-Host ("[simhash] level {0}: phone {1}, PC {2} {3}" -f $lv, $phone[$lv], $pcHash[$lv], $(if ($ok) { 'equal' } else { 'DIFFER' }))
}
if ($bad) { Write-Host "[simhash] FAIL: $bad of $($levels.Count) differ"; exit 1 }
Write-Host "[simhash] PASS: $($levels.Count) levels equal"
exit 0
