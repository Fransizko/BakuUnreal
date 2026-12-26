# Runs one editor script without a window and prints what it says: try.ps1 -s try_maker.py
param($s='try_maker.py',$limit=100,$more='')
. "$PSScriptRoot\yollar.ps1"
$l="$Root\Logs\try_$(Get-Date -Format MMdd_HHmmss).log"
$p=Start-Process "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList "`"$Root\Baku\Baku.uproject`"",'-run=pythonscript',"-script=`"$RootF/Baku/Scripts/$s $more`"",'-AllowCommandletRendering','-unattended','-nopause','-nosplash',"-abslog=$l" -PassThru -WindowStyle Hidden; $null=$p.Handle; $t=Get-Date
while(-not $p.HasExited -and ((Get-Date)-$t).TotalSeconds -lt $limit){ Start-Sleep 1 }; "seconds $([int]((Get-Date)-$t).TotalSeconds) finished $($p.HasExited)"; Select-String -Path $l -Pattern 'BAKU|Traceback|Error:|Ensure|Fatal' | Select-Object -Last 40 | ForEach-Object { $_.Line.Substring([Math]::Min(30,$_.Line.Length)) }
