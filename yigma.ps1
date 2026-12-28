# Packs the game in rounds: after a big import the cook can run out of memory, the next round goes on where it stopped. yigma.ps1 [-rounds 12]
param($rounds=12)
. "$PSScriptRoot\yollar.ps1" -NoUE
for($k=1;$k -le $rounds;$k++){
 $t=Get-Date; & "$PSScriptRoot\package.ps1" *> "$Root\Logs\yig_$k.txt"
 # package.log must be from this round, otherwise an old success would be reported
 $l=Get-Item "$Root\Logs\package.log" -ErrorAction SilentlyContinue; if(-not $l -or $l.LastWriteTime -lt $t){ "round $k did not start: $((Get-Content "$Root\Logs\yig_$k.txt" | Select-Object -Last 1))"; exit 6 }
 $s=Get-Content $l.FullName -Raw; $ok=$s -match 'BUILD SUCCESSFUL'; $left=([regex]::Matches($s,'Cooked packages (\d+) Packages Remain (\d+)') | Select-Object -Last 1).Value
 "round $k $((Get-Date).ToString('HH:mm')) minutes $([math]::Round(((Get-Date)-$t).TotalMinutes,1)) $(if($ok){'DONE'}else{'stopped'}) $left"; if($ok){ exit 0 }; if($s -match 'error C\d{4}'){ 'the code does not compile'; exit 1 }; Start-Sleep 5 }
exit 2
