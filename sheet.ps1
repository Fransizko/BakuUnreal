param($out,[string[]]$files,$w=960)
Add-Type -AssemblyName System.Drawing; $h=[int]($w*9/16); $n=$files.Count; $b=New-Object Drawing.Bitmap ($w*2),($h*[math]::Ceiling($n/2)); $g=[Drawing.Graphics]::FromImage($b); $g.InterpolationMode='HighQualityBicubic'; $f=New-Object Drawing.Font 'Segoe UI',18
for($i=0;$i -lt $n;$i++){ $m=[Drawing.Image]::FromFile($files[$i]); $x=($i%2)*$w; $y=[math]::Floor($i/2)*$h; $g.DrawImage($m,$x,$y,$w,$h); $g.DrawString((Split-Path $files[$i] -Parent | Split-Path -Leaf)+' / '+(Split-Path $files[$i] -Leaf),$f,[Drawing.Brushes]::Red,$x+8,$y+6); $m.Dispose() }
$b.Save($out,[Drawing.Imaging.ImageFormat]::Jpeg)
