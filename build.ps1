# Compiles the game. If a run still holds the old file, it is moved aside first.
. "$PSScriptRoot\yollar.ps1"
$d="$Root\Baku\Binaries\Win64"; Get-ChildItem "$d\*.old*.*" -ErrorAction SilentlyContinue | Remove-Item -Force -ErrorAction SilentlyContinue
if(Test-Path "$d\UnrealEditor-Baku.dll"){ try { $h=[IO.File]::Open("$d\UnrealEditor-Baku.dll",'Open','ReadWrite','None'); $h.Close() } catch { $k=Get-Date -Format HHmmss; Rename-Item "$d\UnrealEditor-Baku.dll" "UnrealEditor-Baku.old$k.dll"; if(Test-Path "$d\UnrealEditor-Baku.pdb"){ Rename-Item "$d\UnrealEditor-Baku.pdb" "UnrealEditor-Baku.old$k.pdb" -ErrorAction SilentlyContinue }; 'old file moved aside' } }
& "$UE\Engine\Build\BatchFiles\Build.bat" BakuEditor Win64 Development "-Project=$Root\Baku\Baku.uproject" -WaitMutex -NoHotReload 2>&1 | Select-String 'error|Result' | Select-Object -Unique -First 16 | ForEach-Object { "$_".Substring(0,[Math]::Min(260,"$_".Length)) }
