param($names,$out='sheet')
$Root=(Resolve-Path "$PSScriptRoot\..\..").Path
Add-Type -AssemblyName System.Drawing; $d="$Root\Shots\bax"; $L=$names -split ','; $w=825;$h=480;$c=2; $b=New-Object Drawing.Bitmap ($w*$c),($h*[Math]::Ceiling($L.Count/$c)); $g=[Drawing.Graphics]::FromImage($b); $g.InterpolationMode='HighQualityBicubic'; $f=New-Object Drawing.Font 'Segoe UI',16
for($i=0;$i -lt $L.Count;$i++){ $m=[Drawing.Image]::FromFile("$d\$($L[$i]).png"); $x=($i%$c)*$w;$y=[math]::Floor($i/$c)*$h; $g.DrawImage($m,$x,$y,$w,$h); $m.Dispose(); $g.DrawString($L[$i],$f,[Drawing.Brushes]::Red,$x+4,$y+2) }; $b.Save("$d\$out.jpg",[Drawing.Imaging.ImageFormat]::Jpeg)
