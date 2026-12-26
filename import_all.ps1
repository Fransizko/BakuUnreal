# The whole city: two processes bring the meshes, then the map is written. Only changed pieces are imported.
param($area='all')
. "$PSScriptRoot\yollar.ps1" -NoUE
$jobs=0..1 | ForEach-Object { Start-Process powershell -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File',"$Root\run_import.ps1",'-area',$area,'-mode','part','-i',$_,'-n',2 -PassThru -WindowStyle Hidden }; $jobs | ForEach-Object { $_.WaitForExit() }
0..1 | ForEach-Object { Select-String -Path (Get-Content "$Root\Logs\part$_.txt") -Pattern 'BAKU part|Traceback|LogPython: Error|not imported|not dressed' | Select-Object -Last 3 | ForEach-Object { $_.Line.Substring(12,[Math]::Min(190,$_.Line.Length-12)) } }
if(0..1 | Where-Object { -not (Select-String -Path (Get-Content "$Root\Logs\part$_.txt") -Pattern 'BAKU DONE' -Quiet) }){ 'a part did not finish: no map written'; exit 8 }
& "$Root\run_import.ps1" -area $area -mode map
Select-String -Path (Get-Content "$Root\Logs\map.txt") -Pattern 'BAKU actors|BAKU DONE|Traceback|LogPython: Error|slots' | Select-Object -Last 6 | ForEach-Object { $_.Line.Substring(12,[Math]::Min(190,$_.Line.Length-12)) }
