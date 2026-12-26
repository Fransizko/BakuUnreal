# Starts the game itself (not the editor), takes the pictures, writes the speed. Stops only its own process.
param($list='bayil',$w=1920,$h=1080,$limit=100,$extra='')
New-Item -ItemType Directory -Force D:\BakuUnreal\Logs | Out-Null; $l="D:\BakuUnreal\Logs\shots_$(Get-Date -Format MMdd_HHmmss).log"
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath','D:\Unreal\DDC','Process'); [Environment]::SetEnvironmentVariable('UE-ZenSubprocessDataPath','D:\Unreal\Zen','Process')
$a="`"D:\BakuUnreal\Baku\Baku.uproject`" /Game/Maps/Baku -game -windowed -ResX=$w -ResY=$h -ForceRes -novsync -nosplash -unattended -BakuShots=D:/BakuUnreal/Shots/$list.txt -abslog=$l $extra"
$p=Start-Process 'D:\Unreal\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList $a -PassThru; $null=$p.Handle; $t=Get-Date; $low=99; $v=0
while(-not $p.HasExited){ $f=(Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory/1MB; if($f -lt $low){$low=$f}; $m=(nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits) -as [int]; if($m -gt $v){$v=$m}; if($f -lt 1.5 -or ((Get-Date)-$t).TotalSeconds -gt $limit){ taskkill /PID $p.Id /T /F | Out-Null; "GUARD stopped my game (commit left $f GB)"; break }; Start-Sleep 1 }
"seconds $([int]((Get-Date)-$t).TotalSeconds), lowest commit left $([math]::Round($low,1)) GB, most video memory $v MB"
Select-String -Path $l -Pattern ': BAKU|Fatal error|Ensure condition' | Select-Object -Last 24 | ForEach-Object { $_.Line }
