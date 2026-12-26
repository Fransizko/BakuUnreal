# Starts the finished game for pictures and speed; the results are in Shots
param($list='bayil',$limit=80,$extra='')
. "$PSScriptRoot\yollar.ps1" -NoUE
Remove-Item "$Root\Shots\speed.txt" -ErrorAction SilentlyContinue; $e=Get-ChildItem "$Root\Oyun\Windows\Baku\Binaries\Win64\*.exe" | Select-Object -First 1
$p=Start-Process $e.FullName -ArgumentList "-windowed -ResX=1920 -ResY=1080 -ForceRes -novsync -unattended -BakuShots=$RootF/Shots/$list.txt $extra" -PassThru; $null=$p.Handle; $t=Get-Date; $v=0; $m=0
while(-not $p.HasExited){ $g=(nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits) -as [int]; if($g -gt $v){$v=$g}; $p.Refresh(); $w=$p.WorkingSet64/1GB; if($w -gt $m){$m=$w}; if(((Get-Date)-$t).TotalSeconds -gt $limit){ Stop-Process -Id $p.Id -Force; 'GUARD stopped'; break }; Start-Sleep 1 }
"exit $($p.ExitCode) seconds $([int]((Get-Date)-$t).TotalSeconds) video MB $v memory GB $([math]::Round($m,1))"; Get-Content "$Root\Shots\speed.txt" -ErrorAction SilentlyContinue
