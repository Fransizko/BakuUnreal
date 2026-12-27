# Bu qovluqdakı versiyanı yığmadan açır ki, yeni işi oynayıb baxasınız. Əvvəl kodu yığın: build.ps1
param([string]$extra = '')
. "$PSScriptRoot\yollar.ps1"
$free = (Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory / 1MB
if ($free -lt 10) { Write-Host ("Boş yaddaş {0:N1} GB-dır, ən azı 10 GB lazımdır. Ağır proqramları bağlayın və ya kompüteri yenidən başladın." -f $free) -ForegroundColor Yellow; Read-Host 'Davam etmək üçün Enter, ləğv üçün pəncərəni bağlayın' }
Start-Process "$UE\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList "`"$Root\Baku\Baku.uproject`" /Game/Maps/Baku -game -fullscreen -nosplash $extra"
