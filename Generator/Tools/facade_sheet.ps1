# Contact sheets of the reference photos, 9 to a sheet with the house numbers: facade_sheet.ps1 -from 0 -count 9 -out x.jpg
param($from=0,$count=9,$out,$only='',$cols=3)
$Root=(Resolve-Path "$PSScriptRoot\..\..").Path
Add-Type -AssemblyName System.Drawing; $d="$Root\Generator\Tools\data\facades\ref"; if($only){ $f=$only -split ',' | ForEach-Object { Get-Item "$d\$_.jpg" } } else { $f=Get-ChildItem $d -Filter *_*.jpg | Where-Object { $_.Name -match "_[01]_" } | Sort-Object Name | Select-Object -Skip $from -First $count }
$w=600;$h=460;$rows=[math]::Ceiling($f.Count/$cols);$b=New-Object Drawing.Bitmap ($w*$cols),($h*$rows);$g=[Drawing.Graphics]::FromImage($b);$g.InterpolationMode='HighQualityBicubic';$ft=New-Object Drawing.Font 'Segoe UI',18,([Drawing.FontStyle]::Bold);$i=0
foreach($q in $f){ $m=[Drawing.Image]::FromFile($q.FullName);$k=[math]::Min(($w-6)/$m.Width,($h-6)/$m.Height);$x=($i%$cols)*$w;$y=[math]::Floor($i/$cols)*$h;$g.DrawImage($m,[int]$x,[int]$y,[int]($m.Width*$k),[int]($m.Height*$k));$g.FillRectangle([Drawing.Brushes]::Black,$x,$y,190,34);$g.DrawString(($q.BaseName -replace "_\d+$",""),$ft,[Drawing.Brushes]::Yellow,$x+2,$y+1);$m.Dispose();$i++ }
$b.Save($out,[Drawing.Imaging.ImageFormat]::Jpeg)
