$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$root=Join-Path $PSScriptRoot 'data/photos'
$tmp=Join-Path $PSScriptRoot '../Logs/photos'
New-Item -ItemType Directory -Force $tmp | Out-Null
foreach($name in 'puppet','hilton','m3','sky','sat','road','n81','tower','w3','q1'){
    $image=[Drawing.Bitmap]::new((Join-Path $root "$name.jpg"))
    $region=[Drawing.Rectangle]::new(0,0,$image.Width,$image.Height)
    if($name -eq 'sat'){$region=[Drawing.Rectangle]::new(2440,2450,1250,1200)}
    $raw=$image.LockBits($region,[Drawing.Imaging.ImageLockMode]::ReadOnly,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
    try{
        $stream=[IO.File]::Create((Join-Path $tmp "$name.bgra"))
        $row=[byte[]]::new($region.Width*4)
        foreach($y in 0..($region.Height-1)){
            [Runtime.InteropServices.Marshal]::Copy([IntPtr]::Add($raw.Scan0,$y*$raw.Stride),$row,0,$row.Length)
            $stream.Write($row,0,$row.Length)
        }
    }finally{$stream.Dispose();$image.UnlockBits($raw);$image.Dispose()}
}
