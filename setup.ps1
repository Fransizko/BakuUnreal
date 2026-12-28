# Oyunun modellərini və teksturalarını (Baku\Content) private anbardan endirib yerinə qoyur.
# Lazımdır: Fransizko/BakuContent anbarına qəbul edilmiş dəvət və GitHub CLI (winget install GitHub.cli ; gh auth login).
# Yenidən işə salmaq olar: hazır hissələr ötürülür, yarımçıq qalan hissə təzədən endirilir.
param([string]$Repo = 'Fransizko/BakuContent', [string]$Tag = 'content-2')
$ErrorActionPreference = 'Stop'
$content = Join-Path $PSScriptRoot 'Baku\Content'
$work = Join-Path $PSScriptRoot '_content'
$tar = Join-Path $env:SystemRoot 'System32\tar.exe'
function Stop-Setup($text) { Write-Host $text -ForegroundColor Red; exit 1 }

if (-not (Get-Command gh -ErrorAction SilentlyContinue)) { Stop-Setup 'GitHub CLI yoxdur. Bunu işə salın: winget install GitHub.cli   sonra yeni pəncərə açın.' }
if (-not (Test-Path $tar)) { Stop-Setup 'tar.exe yoxdur (Windows 10 1803 və ya daha yeni versiya lazımdır).' }
$ErrorActionPreference = 'Continue'
gh auth token *> $null
if ($LASTEXITCODE) { Stop-Setup 'GitHub-a daxil olmamısınız. Bunu işə salın: gh auth login' }
gh release view $Tag -R $Repo *> $null
if ($LASTEXITCODE) { Stop-Setup "$Repo anbarına giriş yoxdur. Dəvəti qəbul edin: https://github.com/$Repo/invitations   və dəvət gələn hesabla daxil olduğunuzu yoxlayın (gh auth status)." }
$ErrorActionPreference = 'Stop'

New-Item -ItemType Directory -Force $content, $work | Out-Null
$free = (New-Object IO.DriveInfo ([IO.Path]::GetPathRoot($PSScriptRoot))).AvailableFreeSpace / 1GB
if ($free -lt 12) { Stop-Setup ('Bu diskdə cəmi {0:N0} GB boş yer var, ən azı 12 GB lazımdır (Unreal üçün daha çox).' -f $free) }

function Get-Part($name) { gh release download $Tag -R $Repo -p $name -D $work --clobber; return }
Get-Part 'SHA256SUMS.txt'; Get-Part 'files.txt'
$sums = Get-Content (Join-Path $work 'SHA256SUMS.txt') | Where-Object { $_ }
if (-not $sums) { Stop-Setup 'Hissələrin siyahısı endirilmədi. İnternetə baxın və skripti yenidən işə salın.' }

$n = 0
foreach ($line in $sums) {
    $n++; $hash, $name = $line -split ' ', 2; $file = Join-Path $work $name; $mark = Join-Path $work ($name + '.' + $hash.Substring(0, 12) + '.done')
    if (Test-Path $mark) { Write-Host "[$n/$($sums.Count)] $name artıq yerindədir"; continue }
    for ($try = 1; ; $try++) {
        if ((Test-Path $file) -and (Get-FileHash $file -Algorithm SHA256).Hash -eq $hash) { break }
        if ($try -gt 3) { Stop-Setup "$name düzgün endirilmədi. Skripti yenidən işə salın." }
        Write-Host "[$n/$($sums.Count)] $name endirilir"
        Get-Part $name
    }
    Write-Host "[$n/$($sums.Count)] $name açılır"
    & $tar -xf $file -C $content
    if ($LASTEXITCODE) { Stop-Setup "$name açılmadı. Unreal-ı bağlayın və skripti yenidən işə salın." }
    New-Item -ItemType File -Force $mark | Out-Null
    Remove-Item $file
}

# hər fayl yerində və düzgün ölçüdə olmalıdır
$bad = 0
foreach ($line in [IO.File]::ReadLines((Join-Path $work 'files.txt'))) {
    if (-not $line) { continue }
    $size, $path = $line -split ' ', 2; $f = New-Object IO.FileInfo (Join-Path $content $path)
    if (-not $f.Exists -or $f.Length -ne [long]$size) { $bad++; if ($bad -le 5) { Write-Host "yoxdur və ya dəyişib: $path" -ForegroundColor Yellow } }
}
if ($bad) { Stop-Setup "$bad fayl yoxdur və ya dəyişib. Hamısını təzədən endirmək üçün _content qovluğunu silin və skripti yenidən işə salın." }
Write-Host 'Hazırdır. Baku\Baku.uproject faylını Unreal Engine 5.9 ilə açın, kodu yığmaq təklifinə Yes basın.' -ForegroundColor Green
