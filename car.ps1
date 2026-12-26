# Starts the game itself (not the editor), walks by itself and checks the ground. Stops only its own process.
param($model=10,$fps=60,$list='bayil',$w=960,$h=540,$limit=100,$extra="",$tag="")
. "$PSScriptRoot\yollar.ps1"
New-Item -ItemType Directory -Force $Root\Logs | Out-Null; $l="$Root\Logs\car_$($model)_$($fps)$($tag)_$(Get-Date -Format MMdd_HHmmss).log"
$a="`"$Root\Baku\Baku.uproject`" /Engine/Maps/Entry?game=/Script/Baku.BakuGameMode -game -BakuEmpty -windowed -ResX=$w -ResY=$h -ForceRes -novsync -nosplash -unattended -BakuCarTest -CarModel=$model -nullrhi -nosound -benchmark -fps=$fps -CarOut=$RootF/Shots/car_$($model)_$fps$tag.txt -abslog=$l $extra"
$p=Start-Process "$UE\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList $a -PassThru; $null=$p.Handle; $t=Get-Date; $low=99; $v=0
while(-not $p.HasExited){ $f=(Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory/1MB; if($f -lt $low){$low=$f}; $m=(nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits) -as [int]; if($m -gt $v){$v=$m}; if($f -lt 1.5 -or ((Get-Date)-$t).TotalSeconds -gt $limit){ taskkill /PID $p.Id /T /F | Out-Null; "GUARD stopped my game (commit left $f GB)"; break }; Start-Sleep 1 }
"seconds $([int]((Get-Date)-$t).TotalSeconds), lowest commit left $([math]::Round($low,1)) GB, most video memory $v MB"
Select-String -Path $l -Pattern 'BAKU (CAR|city)|Fatal error|Ensure condition' | Select-Object -Last 24 | ForEach-Object { $_.Line }
