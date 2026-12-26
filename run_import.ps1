# Runs the import without a window. Stops only its own Unreal if memory runs out.
param($area='all',$mode='map',$i=0,$n=1)
# the map is written anew every time; the previous one is kept in Saved\PreviousMaps
if($mode -eq 'map'){ $map='D:\BakuUnreal\Baku\Content\Maps\Baku.umap'; if(Test-Path $map){ $keep='D:\BakuUnreal\Baku\Saved\PreviousMaps'; New-Item -ItemType Directory -Force $keep | Out-Null; Move-Item $map (Join-Path $keep ('Baku_'+(Get-Date -Format 'MMdd_HHmmss')+'.umap')) } }
# only one preparation or map at a time, and never beside the parts
if($mode -ne 'part'){ $busy=Get-CimInstance Win32_Process -Filter "Name='UnrealEditor-Cmd.exe'" | Where-Object { $_.CommandLine -like '*import_city.py*' -and (Get-Process -Id $_.ProcessId -ErrorAction SilentlyContinue).WorkingSet64 -gt 50MB }; if($busy){ "another import is running: $($busy.ProcessId -join ' ')"; exit 7 } }
$logs="D:\BakuUnreal\Logs"; New-Item -ItemType Directory -Force $logs | Out-Null; $l="$logs\$mode$(if($mode -eq 'part'){$i})_$(Get-Date -Format MMdd_HHmmss).log"; Set-Content "$logs\$mode$(if($mode -eq 'part'){$i}).txt" $l
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath','D:\Unreal\DDC','Process'); [Environment]::SetEnvironmentVariable('UE-ZenSubprocessDataPath','D:\Unreal\Zen','Process')
$p=Start-Process 'D:\Unreal\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' -ArgumentList '"D:\BakuUnreal\Baku\Baku.uproject"','-run=pythonscript',"-script=`"D:/BakuUnreal/Baku/Scripts/import_city.py $area $mode $i $n`"",'-AllowCommandletRendering','-unattended','-nopause','-nosplash',"-abslog=$l" -PassThru -WindowStyle Hidden; $null=$p.Handle; $low=99
while(-not $p.HasExited){ $f=(Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory/1MB; if($f -lt $low){$low=$f}; if($f -lt 1.5){ taskkill /PID $p.Id /T /F | Out-Null; "GUARD stopped my import: $f GB left"; exit 9 }; Start-Sleep 2 }
"exit $($p.ExitCode) lowest free commit GB $([math]::Round($low,1))"
if(Test-Path $l){ Select-String -Path $l -Pattern 'BAKU (actors|DONE|surfaces|no |not |M_|picture)|BAKU part \d finished|Traceback|LogPython: Error' | Select-Object -Last 8 | ForEach-Object { $_.Line.Substring(12,[Math]::Min(190,$_.Line.Length-12)) } }
exit $p.ExitCode
