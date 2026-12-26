# Downloads the game assets (Baku\Content) from the private repository and puts them in place.
# Needs: an accepted invitation to Fransizko/BakuContent and GitHub CLI (winget install GitHub.cli ; gh auth login).
# Safe to run again: finished parts are skipped, a broken download is fetched again.
param([string]$Repo = 'Fransizko/BakuContent', [string]$Tag = 'content-1')
$ErrorActionPreference = 'Stop'
$content = Join-Path $PSScriptRoot 'Baku\Content'
$work = Join-Path $PSScriptRoot '_content'
$tar = Join-Path $env:SystemRoot 'System32\tar.exe'
function Stop-Setup($text) { Write-Host $text -ForegroundColor Red; exit 1 }

if (-not (Get-Command gh -ErrorAction SilentlyContinue)) { Stop-Setup 'GitHub CLI is missing. Run: winget install GitHub.cli   then open a new window.' }
if (-not (Test-Path $tar)) { Stop-Setup 'tar.exe is missing (Windows 10 1803 or newer is needed).' }
$ErrorActionPreference = 'Continue'
gh auth token *> $null
if ($LASTEXITCODE) { Stop-Setup 'You are not signed in to GitHub. Run: gh auth login' }
gh release view $Tag -R $Repo *> $null
if ($LASTEXITCODE) { Stop-Setup "No access to $Repo. Accept the invitation: https://github.com/$Repo/invitations   and check that gh uses the invited account (gh auth status)." }
$ErrorActionPreference = 'Stop'

New-Item -ItemType Directory -Force $content, $work | Out-Null
$free = (New-Object IO.DriveInfo ([IO.Path]::GetPathRoot($PSScriptRoot))).AvailableFreeSpace / 1GB
if ($free -lt 12) { Stop-Setup ('Only {0:N0} GB free on this disk, 12 GB are needed (much more for Unreal itself).' -f $free) }

function Get-Part($name) { gh release download $Tag -R $Repo -p $name -D $work --clobber; return }
Get-Part 'SHA256SUMS.txt'; Get-Part 'files.txt'
$sums = Get-Content (Join-Path $work 'SHA256SUMS.txt') | Where-Object { $_ }
if (-not $sums) { Stop-Setup 'The list of parts could not be downloaded. Check the internet connection and run this again.' }

$n = 0
foreach ($line in $sums) {
    $n++; $hash, $name = $line -split ' ', 2; $file = Join-Path $work $name; $mark = Join-Path $work ($name + '.' + $hash.Substring(0, 12) + '.done')
    if (Test-Path $mark) { Write-Host "[$n/$($sums.Count)] $name is already in place"; continue }
    for ($try = 1; ; $try++) {
        if ((Test-Path $file) -and (Get-FileHash $file -Algorithm SHA256).Hash -eq $hash) { break }
        if ($try -gt 3) { Stop-Setup "$name could not be downloaded correctly. Run this script again." }
        Write-Host "[$n/$($sums.Count)] downloading $name"
        Get-Part $name
    }
    Write-Host "[$n/$($sums.Count)] unpacking $name"
    & $tar -xf $file -C $content
    if ($LASTEXITCODE) { Stop-Setup "$name could not be unpacked. Close Unreal and run this script again." }
    New-Item -ItemType File -Force $mark | Out-Null
    Remove-Item $file
}

# every file must be there with the right size
$bad = 0
foreach ($line in [IO.File]::ReadLines((Join-Path $work 'files.txt'))) {
    if (-not $line) { continue }
    $size, $path = $line -split ' ', 2; $f = New-Object IO.FileInfo (Join-Path $content $path)
    if (-not $f.Exists -or $f.Length -ne [long]$size) { $bad++; if ($bad -le 5) { Write-Host "missing or changed: $path" -ForegroundColor Yellow } }
}
if ($bad) { Stop-Setup "$bad files are missing or changed. To fetch everything again delete the folder _content and run this script once more." }
Write-Host 'Done. Open Baku\Baku.uproject with Unreal Engine 5.9 and answer Yes when it offers to build.' -ForegroundColor Green
