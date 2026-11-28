# Builds (unless -NoBuild), installs and launches GLOWTIDE2 on one device, with the shared-device checks (PLAN 3.3).
#   scripts\deploy-android.ps1 -Serial <name|serial> [-Config dev] [-NoBuild] [-NoLaunch] [-AppArgs '...']
param(
    [Parameter(Mandatory)][string]$Serial,
    [ValidateSet('dev', 'debug', 'release')][string]$Config = 'dev',
    [switch]$NoBuild,
    [switch]$NoLaunch,
    [string]$AppArgs = ''
)
. "$PSScriptRoot\env.ps1"

if (-not $NoBuild) { & "$PSScriptRoot\build-android.ps1" -Config $Config -Offline }
$Serial = Resolve-G2Serial $Serial
Assert-G2Device $Serial
$apk = if ($env:G2_APK) { $env:G2_APK } else { Join-Path $G2_ROOT "android\app\build\outputs\apk\$Config\app-$Config.apk" }  # G2_APK: a frozen APK
& $G2_ADB -s $Serial install -r -t $apk
if ($LASTEXITCODE -ne 0) { throw "install failed on $Serial" }
if (-not $NoLaunch) {
    if (-not (Wait-G2DeviceIdle $Serial -QuietSeconds 2 -TimeoutSeconds 120)) { throw "$Serial stayed busy" }
    $appPid = Start-G2App $Serial $AppArgs
    Write-Host "[deploy] $G2_APP_ID running on $Serial (pid $appPid)"
}
