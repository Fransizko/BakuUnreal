# Packs the game in rounds: after a big import the cook runs out of memory, the next round goes on where it stopped. yigma.ps1 [-rounds 12]
param($rounds=12)
. "$PSScriptRoot\yollar.ps1" -NoUE
for($k=1;$k -le $rounds;$k++){ $t=Get-Date; & "$PSScriptRoot\package.ps1" *> "$Root\Logs\yig_$k.txt"; $s=Get-Content "$Root\Logs\package.log" -Raw; $ok=$s -match 'BUILD SUCCESSFUL'; $left=([regex]::Matches($s,'Cooked packages (\d+) Packages Remain (\d+)') | Select-Object -Last 1).Value
 "round $k $((Get-Date).ToString('HH:mm')) minutes $([math]::Round(((Get-Date)-$t).TotalMinutes,1)) $(if($ok){'DONE'}else{'stopped'}) $left"; if($ok){ break }; if($s -match 'error C\d{4}'){ 'the code does not compile'; break }; Start-Sleep 5 }
