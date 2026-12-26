# Runs the import without a window. Stops only its own Unreal if memory runs out.
param($area='all',$mode='map',$i=0,$n=1)
. "$PSScriptRoot\yollar.ps1"
# the map is written anew every time; the previous one is kept in Saved\PreviousMaps
if($false){ $map="$Root\Baku\Content\Maps\Baku.umap"; if(Test-Path $map){ $keep="$Root\Baku\Saved\PreviousMaps"; New-Item -ItemType Directory -Force $keep | Out-Null; Move-Item $map (Join-Path $keep ('Baku_'+(Get-Date -Format 'MMdd_HHmmss')+'.umap')) } }
$l="$Root\people.log"; Remove-Item $l -ErrorAction SilentlyContinue
$p=Start-Process "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList "`"$Root\Baku\Baku.uproject`"",'-run=pythonscript',"-script=`"$RootF/Baku/Scripts/import_people.py`"",'-AllowCommandletRendering','-unattended','-nopause','-nosplash',"-abslog=$l" -PassThru -WindowStyle Hidden; $null=$p.Handle; $low=99
while(-not $p.HasExited){ $f=(Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory/1MB; if($f -lt $low){$low=$f}; if($f -lt 1.5){ taskkill /PID $p.Id /T /F | Out-Null; "GUARD stopped my import: $f GB left"; exit 9 }; Start-Sleep 2 }
"exit $($p.ExitCode) lowest free commit GB $([math]::Round($low,1))"
