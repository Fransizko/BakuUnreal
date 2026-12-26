# Layihənin və Unreal-ın yerini tapır. Başqa skriptlər onu belə çağırır: . "$PSScriptRoot\yollar.ps1"
# Unreal tapılmasa, yerini özünüz göstərin: $env:BAKU_UE='C:\...\UE_5.9'
param([switch]$NoUE)
$Root = $PSScriptRoot
$RootF = $Root -replace '\\', '/'
foreach ($n in 'Logs', 'Shots') { if (-not (Test-Path "$Root\$n")) { New-Item -ItemType Directory -Force "$Root\$n" | Out-Null } }
$UE = $null
if (-not $NoUE) {
    $places = @($env:BAKU_UE, (Join-Path (Split-Path $Root) 'Unreal\UE_5.9'), (Join-Path (Split-Path $Root -Qualifier) '\Unreal\UE_5.9'))
    $places += (Get-ItemProperty 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.9' -ErrorAction SilentlyContinue).InstalledDirectory
    $dat = "$env:ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat"
    if (Test-Path $dat) { $places += (Get-Content $dat -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -eq 'UE_5.9' } | ForEach-Object { $_.InstallLocation } }
    $places += (Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue).'5.9'
    $places += "$env:ProgramFiles\Epic Games\UE_5.9"
    $UE = $places | Where-Object { $_ -and (Test-Path (Join-Path $_ 'Engine\Binaries\Win64\UnrealEditor.exe')) } | Select-Object -First 1
    if (-not $UE) { Write-Host 'Unreal Engine 5.9 tapılmadı. Yerini göstərin, məsələn: $env:BAKU_UE=''C:\Epic Games\UE_5.9''' -ForegroundColor Red; exit 3 }
    # Unreal-ın yanında DDC və Zen qovluqları varsa, keş ora yazılır (C: diski dolmasın deyə)
    $near = Split-Path $UE
    if (Test-Path "$near\DDC") { [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath', "$near\DDC", 'Process') }
    if (Test-Path "$near\Zen") { [Environment]::SetEnvironmentVariable('UE-ZenSubprocessDataPath', "$near\Zen", 'Process') }
}
