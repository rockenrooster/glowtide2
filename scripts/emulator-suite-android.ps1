# The device checks on the PC's Android emulator (the owner, 2026-11-28: test on an emulator instead of the 12R), one by
# one with timeouts sized for a software-rendered emulator (it is many times slower than a phone: its frame rates and
# timings are not a phone's). Boot it first (CLAUDE.md: AVD Glowtide2_API35 on port 5600, its qemu process held to
# $G2_CPU_MASK) and install nothing else on it. Output: captures\emulator\suite.log.
#   scripts\emulator-suite-android.ps1 [-Serial emulator-5600]
param([string]$Serial = 'emulator-5600')
$ErrorActionPreference = 'Continue'
Set-Location (Split-Path -Parent $PSScriptRoot)
New-Item -ItemType Directory -Force captures\emulator | Out-Null
$log = 'captures\emulator\suite.log'
"[suite] start $(Get-Date -Format 'HH:mm:ss') on $Serial" | Set-Content $log
function Step([string]$name, [string]$script, [string[]]$argv) {
    "[suite] >>> $name $(Get-Date -Format 'HH:mm:ss')" | Add-Content $log
    & pwsh -NoProfile -File "scripts\$script" @argv *>&1 | ForEach-Object { "$_" } | Add-Content $log
    "[suite] <<< $name exit $LASTEXITCODE $(Get-Date -Format 'HH:mm:ss')" | Add-Content $log
}
Step 'install dev' 'deploy-android.ps1' @('-Serial', $Serial, '-NoBuild', '-NoLaunch')
Step 'flow test' 'flow-android.ps1' @('-Serial', $Serial, '-NoInstall', '-TimeoutSeconds', '2700')
Step 'determinism' 'simhash-android.ps1' @('-Serial', $Serial, '-TimeoutSeconds', '2400')
Step 'back key' 'backkey-android.ps1' @('-Serial', $Serial)
Step 'save through force-stop' 'save-android.ps1' @('-Serial', $Serial)
Step 'cold start' 'coldstart-android.ps1' @('-Serial', $Serial, '-Runs', '3')
Step 'lifecycle' 'lifecycle-android.ps1' @('-Serial', $Serial, '-Cycles', '10', '-AppArgs', '--level 8 --bot greedy')
Step 'bench flood' 'bench-android.ps1' @('-Serial', $Serial, '-Scenario', 'bench_flood', '-Seconds', '60', '-Warmup', '30')
Step 'release APK' 'release-check-android.ps1' @('-Serial', $Serial)
"[suite] done $(Get-Date -Format 'HH:mm:ss')" | Add-Content $log
