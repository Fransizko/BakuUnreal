# Invented badges for this game. None copies a real maker's mark.
Add-Type -AssemblyName System.Drawing
$d=Split-Path $MyInvocation.MyCommand.Path; $b=New-Object Drawing.Bitmap 1024,1024; $g=[Drawing.Graphics]::FromImage($b); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAlias'
$si=[Drawing.Color]::FromArgb(225,228,232); $dk=[Drawing.Color]::FromArgb(28,30,36); $S=New-Object Drawing.SolidBrush $si; $K=New-Object Drawing.SolidBrush $dk
function Cell($i){ $script:x=($i%4)*256; $script:y=[math]::Floor($i/4)*256; $g.FillRectangle($K,$x,$y,256,256) }
function Pen($w){ New-Object Drawing.Pen $si,$w }
function Poly($pts){ $a=@(); for($i=0;$i -lt $pts.Count;$i+=2){ $a+=New-Object Drawing.PointF ($x+$pts[$i]),($y+$pts[$i+1]) }; $p=New-Object Drawing.Drawing2D.GraphicsPath; $p.AddClosedCurve([Drawing.PointF[]]$a,.45); $g.FillPath($S,$p) }
function Word($t,$z){ $f=New-Object Drawing.Font 'Arial Black',$z,([Drawing.FontStyle]::Bold),([Drawing.GraphicsUnit]::Pixel); $sf=New-Object Drawing.StringFormat; $sf.Alignment='Center'; $sf.LineAlignment='Center'; $sf.FormatFlags='NoWrap'; $g.DrawString($t,$f,$S,(New-Object Drawing.RectangleF ($x-30),$y,316,262),$sf) }
Cell 0; $g.DrawEllipse((Pen 16),$x+18,$y+18,220,220); Poly @(128,40,146,96,140,196,128,214,116,196,110,96); Poly @(82,92,104,136,112,196,96,196,74,146); Poly @(174,92,182,146,160,196,144,196,152,136)
Cell 1; $g.DrawEllipse((Pen 14),$x+14,$y+48,228,160); Poly @(120,182,96,150,104,112,136,88,160,74,150,100,164,136,150,172); $g.FillEllipse($K,$x+116,$y+118,28,34)
Cell 2; $g.DrawEllipse((Pen 14),$x+14,$y+52,228,152); $g.DrawBezier((Pen 26),($x+62),($y+160),($x+100),($y+60),($x+156),($y+200),($x+194),($y+96))
Cell 3; Word 'QAYA' 74
Cell 4; $g.DrawEllipse((Pen 14),$x+20,$y+34,216,188); $g.FillRectangle($S,$x+98,$y+78,60,110); $g.FillRectangle($S,$x+88,$y+66,80,18); for($i=0;$i -lt 4;$i++){$g.FillRectangle($K,$x+98,$y+100+$i*22,60,5)}
Cell 5; Word 'NUR' 92
Cell 6; $g.DrawEllipse((Pen 14),$x+18,$y+18,220,220); Word 'BT' 100
Cell 7; Poly @(128,56,206,92,206,164,128,200,50,164,50,92); $p=New-Object Drawing.SolidBrush $dk; $g.FillEllipse($p,$x+96,$y+96,64,64)
Cell 8; $g.DrawEllipse((Pen 18),$x+18,$y+18,220,220); $g.FillPie((New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(110,60,150))),$x+48,$y+48,160,160,0,180); $g.FillPie($S,$x+48,$y+48,160,160,180,180)
$g.Dispose(); $b.Save((Join-Path $d '..\..\..\Assets\Baku\Resources\Textures\emblem.png'),[Drawing.Imaging.ImageFormat]::Png)
